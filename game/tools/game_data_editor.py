"""Typed, searchable editor for authored game data."""

from __future__ import annotations

import json

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QKeySequence
from PySide6.QtWidgets import (
    QCheckBox, QComboBox, QDoubleSpinBox, QFormLayout, QHBoxLayout, QLabel, QDialog,
    QLineEdit, QMessageBox, QPushButton, QSpinBox, QSplitter, QStackedWidget,
    QStyle, QTreeWidget, QTreeWidgetItem, QVBoxLayout, QWidget, QTabWidget,
    QTableWidget, QTableWidgetItem, QAbstractItemView, QHeaderView,
)

from game_data import GameDataStore, HEALING_ITEMS, RULE_GROUPS, SHOP_ITEMS, preview_balance


class GameDataWidget(QWidget):
    rebuildRequested = Signal()

    def __init__(self, root, parent=None):
        super().__init__(parent)
        self.store = GameDataStore(root)
        self.balance_dialog = None
        self.changes_dialog = None
        self._build_ui()
        self.populate()

    def button(self, text, icon, callback):
        button = QPushButton(self.style().standardIcon(icon), text)
        button.setToolTip(text)
        button.clicked.connect(callback)
        return button

    def _build_ui(self):
        layout = QVBoxLayout(self)
        toolbar = QHBoxLayout()
        self.search = QLineEdit()
        self.search.setPlaceholderText("Search parameters, items, monsters, districts")
        self.search.textChanged.connect(self.filter_tree)
        toolbar.addWidget(self.search, 1)
        self.undo_button = self.button("", QStyle.StandardPixmap.SP_ArrowBack, self.undo_edit)
        self.undo_button.setToolTip("Undo edit (Ctrl+Z)")
        self.undo_button.setShortcut(QKeySequence.StandardKey.Undo)
        self.redo_button = self.button("", QStyle.StandardPixmap.SP_ArrowForward, self.redo_edit)
        self.redo_button.setToolTip("Redo edit (Ctrl+Shift+Z)")
        self.redo_button.setShortcut(QKeySequence.StandardKey.Redo)
        toolbar.addWidget(self.undo_button)
        toolbar.addWidget(self.redo_button)
        self.changes_button = self.button("Changes", QStyle.StandardPixmap.SP_FileDialogDetailedView,
                          self.show_changes)
        toolbar.addWidget(self.changes_button)
        toolbar.addWidget(self.button("Reload", QStyle.StandardPixmap.SP_BrowserReload, self.request_reload))
        toolbar.addWidget(self.button("Validate", QStyle.StandardPixmap.SP_DialogApplyButton, self.validate))
        toolbar.addWidget(self.button("Save source", QStyle.StandardPixmap.SP_DialogSaveButton, self.save_source))
        toolbar.addWidget(self.button("Save + rebuild", QStyle.StandardPixmap.SP_BrowserReload, self.save_and_rebuild))
        layout.addLayout(toolbar)
        splitter = QSplitter(Qt.Orientation.Horizontal)
        self.tree = QTreeWidget()
        self.tree.setHeaderLabels(["Parameter", "Value"])
        self.tree.setColumnWidth(0, 360)
        self.tree.currentItemChanged.connect(self.load_field)
        splitter.addWidget(self.tree)
        panel = QWidget()
        panel.setMinimumWidth(280)
        panel_layout = QVBoxLayout(panel)
        form = QFormLayout()
        panel_layout.addLayout(form)
        panel_layout.addStretch(1)
        self.field_path = QLabel()
        self.field_path.setWordWrap(True)
        self.source = QLabel()
        self.source.setWordWrap(True)
        self.source.setTextInteractionFlags(Qt.TextInteractionFlag.TextSelectableByMouse)
        form.addRow("Field", self.field_path)
        form.addRow("Source", self.source)
        self.editors = QStackedWidget()
        self.editors.setFixedHeight(34)
        self.integer = QSpinBox()
        self.decimal = QDoubleSpinBox()
        self.decimal.setDecimals(4)
        self.boolean = QCheckBox()
        self.text = QLineEdit()
        self.choice = QComboBox()
        self.summary = QLabel()
        for editor in (self.integer, self.decimal, self.boolean, self.text, self.choice, self.summary):
            editor.setMaximumHeight(32)
            self.editors.addWidget(editor)
        form.addRow("Value", self.editors)
        self.apply_button = self.button("Apply field", QStyle.StandardPixmap.SP_DialogApplyButton, self.apply_field)
        form.addRow(self.apply_button)
        self.revert_button = self.button("Revert field", QStyle.StandardPixmap.SP_DialogResetButton, self.revert_field)
        self.revert_button.setToolTip("Restore the last saved value")
        form.addRow(self.revert_button)
        self.add_button = self.button("Add row", QStyle.StandardPixmap.SP_FileDialogNewFolder, self.add_row)
        self.remove_button = self.button("Remove row", QStyle.StandardPixmap.SP_TrashIcon, self.remove_row)
        form.addRow(self.add_button)
        form.addRow(self.remove_button)
        self.preview_button = self.button("Preview balance", QStyle.StandardPixmap.SP_FileDialogContentsView,
                          self.show_balance_preview)
        form.addRow(self.preview_button)
        splitter.addWidget(panel)
        splitter.setStretchFactor(0, 3)
        splitter.setStretchFactor(1, 1)
        layout.addWidget(splitter, 1)
        self.status = QLabel("Source loaded")
        self.status.setWordWrap(True)
        layout.addWidget(self.status)

    @staticmethod
    def display(value):
        if isinstance(value, (dict, list)):
            return f"{len(value)} entries"
        if isinstance(value, bool):
            return "Yes" if value else "No"
        return str(value)

    def populate(self, selected=None):
        self.tree.clear()
        for name, document in self.store.documents.items():
            changed = document != json.loads(self.store.originals[name])
            root = QTreeWidgetItem(self.tree, [name + (" *" if changed else ""), self.display(document)])
            root.setData(0, Qt.ItemDataRole.UserRole, (name, []))
            self._append(root, name, [], document)
        self.tree.expandToDepth(0)
        if selected:
            iterator = self._items()
            for item in iterator:
                if item.data(0, Qt.ItemDataRole.UserRole) == selected:
                    self.tree.setCurrentItem(item)
                    break
        if not self.tree.currentItem():
            self.tree.setCurrentItem(self.tree.topLevelItem(0))
        self.filter_tree()
        self.update_history_controls()

    def _append(self, parent, name, path, value):
        entries = value.items() if isinstance(value, dict) else enumerate(value) if isinstance(value, list) else ()
        for key, child in entries:
            label = str(key) if isinstance(key, str) else f"[{key}]"
            item = QTreeWidgetItem(parent, [label, self.display(child)])
            item.setData(0, Qt.ItemDataRole.UserRole, (name, path + [key]))
            item.setToolTip(0, "/".join(map(str, [name, *path, key])))
            self._append(item, name, path + [key], child)

    def _items(self):
        def walk(item):
            yield item
            for index in range(item.childCount()):
                yield from walk(item.child(index))
        for index in range(self.tree.topLevelItemCount()):
            yield from walk(self.tree.topLevelItem(index))

    def filter_tree(self, *_):
        words = self.search.text().lower().split()
        def visit(item):
            name, path = item.data(0, Qt.ItemDataRole.UserRole)
            text = " ".join(map(str, [name, *path, item.text(1)])).lower().replace("_", " ")
            matched = all(word.replace("_", " ") in text for word in words)
            children = [visit(item.child(index)) for index in range(item.childCount())]
            visible = matched or any(children)
            item.setHidden(not visible)
            if words and any(children):
                item.setExpanded(True)
            return visible
        for index in range(self.tree.topLevelItemCount()):
            visit(self.tree.topLevelItem(index))

    def selection(self):
        item = self.tree.currentItem()
        return item.data(0, Qt.ItemDataRole.UserRole) if item else None

    def load_field(self, *_):
        selection = self.selection()
        if not selection:
            return
        name, path = selection
        value = self.store.value(name, path)
        self.field_path.setText(" / ".join(map(str, [name, *path])))
        self.source.setText(str(self.store.paths[name].relative_to(self.store.root)))
        locked = not path or path[-1] in ("runtime_id", "id") or "chunk" in path and name != "Item Placements"
        if name == "Cave Layout" and path and path[0] in ("width", "height", "tile_size"):
            locked = True
        if name == "Items" and len(path) == 2 and path[-1] == "heal" and path[0] not in HEALING_ITEMS:
            locked = True
        if name == "Items" and len(path) == 2 and path[-1] == "buy" and path[0] not in SHOP_ITEMS:
            locked = True
        self.apply_button.setEnabled(not locked and not isinstance(value, (dict, list)))
        self.revert_button.setEnabled(self.apply_button.isEnabled())
        if type(value) is bool:
            self.boolean.setChecked(value)
            editor = self.boolean
        elif type(value) in (int, float):
            low, high = -32768, 1000000000
            if name == "Gameplay" and len(path) == 2:
                _cpp_type, low, high = RULE_GROUPS[path[0]][path[1]]
            if name == "Items" and len(path) == 2:
                low, high = 0, 255 if path[-1] in ("heal", "bonus_weight") else 65535
            editor = self.integer if type(value) is int else self.decimal
            editor.setRange(low, high)
            editor.setValue(value)
        elif isinstance(value, str):
            choices = None
            if path and path[-1] == "item":
                choices = list(self.store.documents["Items"])
            elif path and path[-1] == "enemy":
                choices = list(self.store.documents["Monsters"])
            elif path and path[-1] == "behavior":
                choices = ["skirmisher", "brute"]
            if choices:
                self.choice.clear()
                self.choice.addItems(choices)
                self.choice.setCurrentText(value)
                editor = self.choice
            else:
                self.text.setText(value)
                editor = self.text
        else:
            self.summary.setText(self.display(value))
            editor = self.summary
        self.editors.setCurrentWidget(editor)
        self.add_button.setEnabled(name == "Item Placements" or name == "Drop Tables" and bool(path))
        self.remove_button.setEnabled((name == "Item Placements" and bool(path))
                                      or (name == "Drop Tables" and len(path) >= 2))

    def apply_field(self):
        name, path = self.selection()
        editor = self.editors.currentWidget()
        value = (editor.value() if editor in (self.integer, self.decimal)
                 else self.boolean.isChecked() if editor is self.boolean
                 else self.choice.currentText() if editor is self.choice else self.text.text())
        try:
            self.store.set_value(name, path, value)
        except ValueError as error:
            self.status.setText(str(error))
            return
        self.tree.currentItem().setText(1, self.display(value))
        self.update_history_controls()
        self.status.setText("Unsaved changes")

    def update_history_controls(self):
        self.undo_button.setEnabled(bool(self.store.undo_stack))
        self.redo_button.setEnabled(bool(self.store.redo_stack))
        changes = self.store.pending_changes()
        self.changes_button.setText(f"Changes ({len(changes)})")
        self.changes_button.setEnabled(bool(changes))
        for index in range(self.tree.topLevelItemCount()):
            item = self.tree.topLevelItem(index)
            name, _path = item.data(0, Qt.ItemDataRole.UserRole)
            changed = self.store.documents[name] != json.loads(self.store.originals[name])
            item.setText(0, name + (" *" if changed else ""))

    def undo_edit(self):
        selection = self.store.undo()
        if selection:
            self.populate(selection)
            self.status.setText("Edit undone")

    def redo_edit(self):
        selection = self.store.redo()
        if selection:
            self.populate(selection)
            self.status.setText("Edit restored")

    def revert_field(self):
        selection = self.selection()
        if not selection:
            return
        try:
            self.store.revert_field(*selection)
        except ValueError as error:
            self.status.setText(str(error))
            return
        self.populate(selection)
        self.status.setText("Last saved value restored")

    def show_changes(self):
        if self.changes_dialog is not None:
            self.changes_dialog.close()
            self.changes_dialog.deleteLater()
        dialog = QDialog(self)
        dialog.setWindowTitle("Pending Source Changes")
        dialog.resize(900, 520)
        layout = QVBoxLayout(dialog)
        tree = QTreeWidget()
        tree.setObjectName("pendingChanges")
        tree.setHeaderLabels(["Field", "Saved", "Draft"])
        tree.setColumnWidth(0, 420)
        for change in self.store.pending_changes():
            field = "/".join(map(str, [change["document"], *change["path"]]))
            before, after = (json.dumps(change[key], ensure_ascii=True) for key in ("before", "after"))
            item = QTreeWidgetItem(tree, [field, before, after])
            for column, value in enumerate((field, before, after)):
                item.setToolTip(column, value)
        layout.addWidget(tree)
        self.changes_dialog = dialog
        dialog.show()

    def row_container(self):
        name, path = self.selection()
        if name == "Item Placements":
            return name, [], self.store.documents[name]
        if name == "Drop Tables" and path:
            return name, path[:1], self.store.value(name, path[:1])
        raise ValueError("select a placement or drop table")

    def add_row(self):
        try:
            name, path, rows = self.row_container()
            if name == "Item Placements":
                row = {"chunk": [0, 0], "x": 320, "y": 320, "item": "APPLE",
                       "amount": 1, "respawn_ms": 60000, "in_cave": False}
            else:
                row = {"item": "APPLE", "chance": 100, "minimum": 1, "maximum": 1}
            self.store.edit_row(name, path, len(rows), row)
            self.populate((name, path + [len(rows)-1]))
            self.status.setText("Unsaved row added")
        except ValueError as error:
            self.status.setText(str(error))

    def remove_row(self):
        selection = self.selection()
        try:
            name, path, rows = self.row_container()
            index = selection[1][len(path)]
            self.store.edit_row(name, path, index)
            self.populate((name, path))
            self.status.setText("Unsaved row removed")
        except (ValueError, IndexError, TypeError) as error:
            self.status.setText(str(error))

    def show_balance_preview(self):
        try:
            preview = preview_balance(self.store.documents["Gameplay"], self.store.root)
        except (ValueError, OSError) as error:
            self.status.setText("Preview failed: " + str(error))
            return
        if self.balance_dialog is not None:
            self.balance_dialog.close()
            self.balance_dialog.deleteLater()
        dialog = QDialog(self)
        dialog.setWindowTitle("Draft Balance")
        dialog.resize(780, 560)
        layout = QVBoxLayout(dialog)
        tabs = QTabWidget()
        layout.addWidget(tabs)
        specifications = (
            ("Progression", "levels", (("level", "Level"), ("total_xp", "Total XP"),
                                       ("next_level_xp", "To Next Level"), ("max_hp", "Max HP"))),
            ("Crafting", "recipes", (("recipe", "Recipe"), ("material", "Material"), ("cost", "Cost"),
                                     ("output", "Output"), ("xp", "XP"), ("duration_ms", "Time (ms)"))),
        )
        for label, key, columns in specifications:
            rows = preview[key]
            table = QTableWidget(len(rows), len(columns))
            table.setObjectName(key)
            table.setHorizontalHeaderLabels([title for _field, title in columns])
            table.verticalHeader().hide()
            table.horizontalHeader().setSectionResizeMode(QHeaderView.ResizeMode.Stretch)
            table.setAlternatingRowColors(True)
            table.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
            table.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectRows)
            for row_index, row in enumerate(rows):
                for column, (field, _title) in enumerate(columns):
                    item = QTableWidgetItem()
                    item.setData(Qt.ItemDataRole.DisplayRole, row[field])
                    table.setItem(row_index, column, item)
            tabs.addTab(table, label)
        self.balance_dialog = dialog
        dialog.show()
        self.status.setText("Draft balance preview ready")

    def validate(self):
        try:
            self.store.validate()
            self.status.setText("Validation passed")
            return True
        except (ValueError, KeyError, TypeError, IndexError) as error:
            self.status.setText("Validation failed: " + str(error))
            return False

    def save_source(self):
        try:
            changed = self.store.save()
            self.populate(self.selection())
            self.status.setText("Saved: " + ", ".join(changed) if changed else "No source changes")
            return True
        except (ValueError, KeyError, TypeError, IndexError, OSError) as error:
            self.status.setText("Save failed: " + str(error))
            return False

    def save_and_rebuild(self):
        if self.save_source():
            self.rebuildRequested.emit()

    def request_reload(self):
        if self.store.dirty and QMessageBox.question(self, "Reload game data", "Discard unsaved game-data changes?") != QMessageBox.StandardButton.Yes:
            return
        self.store.reload()
        self.populate()
        self.status.setText("Source reloaded")

    def reload(self):
        if not self.store.dirty:
            self.store.reload()
            self.populate()