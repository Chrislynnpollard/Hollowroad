"""Interactive desktop editor for authored Woodland district sources."""

from __future__ import annotations

import json
import copy
from landscape import compose as compose_landscape, profile as landscape_profile, visual_tree, tile_asset
from pathlib import Path

from PIL import Image
from PIL.ImageQt import ImageQt
from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor, QPainter, QPen, QPixmap
from PySide6.QtWidgets import (
    QCheckBox, QComboBox, QDialog, QDialogButtonBox, QFormLayout,
    QGraphicsScene, QGraphicsView, QGroupBox, QHBoxLayout, QLabel,
    QLineEdit, QPushButton, QSpinBox, QSplitter, QVBoxLayout, QWidget,
    QMessageBox, QScrollArea,
)

from world_builder_data import WorldBuilderData
from game_data import GameDataStore


class WorldCanvas(QGraphicsView):
    mapClicked = Signal(float, float)

    def __init__(self, scene, parent=None):
        super().__init__(scene, parent)
        self.setDragMode(QGraphicsView.DragMode.ScrollHandDrag)
        self.setTransformationAnchor(QGraphicsView.ViewportAnchor.AnchorUnderMouse)
        self.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform, False)
        self.setBackgroundBrush(QColor("#1b211d"))

    def mousePressEvent(self, event):
        if event.button() == Qt.MouseButton.LeftButton:
            point = self.mapToScene(event.pos())
            self.mapClicked.emit(point.x(), point.y())
        super().mousePressEvent(event)

    def wheelEvent(self, event):
        factor = 1.2 if event.angleDelta().y() > 0 else 1 / 1.2
        scale = self.transform().m11() * factor
        if .2 <= scale <= 8:
            self.scale(factor, factor)
        event.accept()


class WorldBuilderWidget(QWidget):
    rebuildRequested = Signal()

    def __init__(self, project, parent=None):
        super().__init__(parent)
        self.project = project
        self.data = WorldBuilderData(project.root)
        self.placement_data = GameDataStore(project.root)
        self.selected_cell = (0, 0)
        self.grid_items = []
        self.marker_items = []
        self._build_ui()
        self._populate_maps()

    def _build_ui(self):
        root = QVBoxLayout(self)
        toolbar = QHBoxLayout()
        self.map_choice = QComboBox()
        self.map_choice.currentIndexChanged.connect(self.load_map)
        toolbar.addWidget(QLabel("District"))
        toolbar.addWidget(self.map_choice, 1)
        self.tool_choice = QComboBox()
        self.tool_choice.addItems(("Inspect", "Paint tile", "Place prop", "Move prop", "Place spawn", "Place item"))
        toolbar.addWidget(QLabel("Tool"))
        toolbar.addWidget(self.tool_choice)
        self.show_grid = QCheckBox("16 px grid")
        self.show_grid.setChecked(True)
        self.show_grid.toggled.connect(self.render_map)
        toolbar.addWidget(self.show_grid)
        fit_button = QPushButton("Fit map")
        fit_button.clicked.connect(self.fit_map)
        toolbar.addWidget(fit_button)
        reload_button = QPushButton("Reload source")
        reload_button.clicked.connect(self.discard_and_reload)
        toolbar.addWidget(reload_button)
        root.addLayout(toolbar)

        splitter = QSplitter(Qt.Orientation.Horizontal)
        self.scene = QGraphicsScene(self)
        self.view = WorldCanvas(self.scene)
        self.view.mapClicked.connect(self.map_clicked)
        splitter.addWidget(self.view)

        panel = QWidget()
        panel.setMinimumWidth(320)
        panel_layout = QVBoxLayout(panel)
        self.cell_info = QLabel("Click a cell to inspect it.")
        self.cell_info.setWordWrap(True)
        panel_layout.addWidget(self.cell_info)

        terrain_box = QGroupBox("Terrain")
        terrain_form = QFormLayout(terrain_box)
        self.tile_choice = QComboBox()
        terrain_form.addRow("Tile", self.tile_choice)
        paint_button = QPushButton("Apply tile to selected cell")
        paint_button.clicked.connect(self.paint_selected_tile)
        terrain_form.addRow(paint_button)
        panel_layout.addWidget(terrain_box)

        prop_box = QGroupBox("Props and resources")
        prop_form = QFormLayout(prop_box)
        self.prop_slot = QComboBox()
        self.prop_asset = QComboBox()
        self.prop_x = QSpinBox()
        self.prop_y = QSpinBox()
        for spin in (self.prop_x, self.prop_y):
            spin.setRange(0, 768)
        prop_form.addRow("Stable slot", self.prop_slot)
        prop_form.addRow("Asset palette", self.prop_asset)
        prop_form.addRow("X", self.prop_x)
        prop_form.addRow("Y", self.prop_y)
        prop_button = QPushButton("Place selected asset / move slot")
        prop_button.clicked.connect(self.apply_prop)
        prop_form.addRow(prop_button)
        prop_actions = QHBoxLayout()
        self.add_prop_button = QPushButton("Add at selected cell")
        self.add_prop_button.clicked.connect(self.add_prop)
        self.remove_prop_button = QPushButton("Remove slot")
        self.remove_prop_button.clicked.connect(self.remove_prop)
        prop_actions.addWidget(self.add_prop_button)
        prop_actions.addWidget(self.remove_prop_button)
        prop_form.addRow(prop_actions)
        panel_layout.addWidget(prop_box)

        spawn_box = QGroupBox("Monster spawn")
        spawn_form = QFormLayout(spawn_box)
        self.spawn_slot = QComboBox()
        self.spawn_slot.currentIndexChanged.connect(self.load_spawn)
        self.spawn_enemy = QComboBox()
        self.spawn_x = QSpinBox()
        self.spawn_y = QSpinBox()
        self.spawn_level = QSpinBox()
        self.spawn_activation = QSpinBox()
        self.spawn_leash = QSpinBox()
        for spin, low, high in ((self.spawn_x, 0, 768), (self.spawn_y, 0, 768),
                                (self.spawn_level, 0, 30), (self.spawn_activation, 4, 120),
                                (self.spawn_leash, 8, 256)):
            spin.setRange(low, high)
        spawn_form.addRow("Slot", self.spawn_slot)
        spawn_form.addRow("Enemy", self.spawn_enemy)
        spawn_form.addRow("X", self.spawn_x)
        spawn_form.addRow("Y", self.spawn_y)
        spawn_form.addRow("Level bonus", self.spawn_level)
        spawn_form.addRow("Activation radius", self.spawn_activation)
        spawn_form.addRow("Leash radius", self.spawn_leash)
        spawn_button = QPushButton("Apply spawn")
        spawn_button.clicked.connect(self.apply_spawn)
        spawn_form.addRow(spawn_button)
        enemy_actions = QHBoxLayout()
        define_enemy_button = QPushButton("New profile")
        define_enemy_button.clicked.connect(self.define_enemy_profile)
        edit_enemy_button = QPushButton("Edit selected profile")
        edit_enemy_button.clicked.connect(self.edit_enemy_profile)
        enemy_actions.addWidget(define_enemy_button)
        enemy_actions.addWidget(edit_enemy_button)
        spawn_form.addRow(enemy_actions)
        panel_layout.addWidget(spawn_box)

        item_box = QGroupBox("Ground items")
        item_form = QFormLayout(item_box)
        self.placement_slot = QComboBox()
        self.placement_slot.currentIndexChanged.connect(self.load_placement)
        self.placement_item = QComboBox()
        self.placement_item.addItems(list(self.placement_data.documents["Items"]))
        self.placement_amount = QSpinBox()
        self.placement_amount.setRange(1, 255)
        self.placement_respawn = QSpinBox()
        self.placement_respawn.setRange(1, 86400)
        self.placement_respawn.setValue(60)
        self.placement_respawn.setSuffix(" s")
        item_form.addRow("Placement", self.placement_slot)
        item_form.addRow("Item", self.placement_item)
        item_form.addRow("Amount", self.placement_amount)
        item_form.addRow("Respawn", self.placement_respawn)
        place_item_button = QPushButton("Apply at selected cell")
        place_item_button.clicked.connect(self.apply_placement)
        remove_item_button = QPushButton("Remove placement")
        remove_item_button.clicked.connect(self.remove_placement)
        item_form.addRow(place_item_button)
        item_form.addRow(remove_item_button)
        panel_layout.addWidget(item_box)

        panel_layout.addStretch(1)
        buttons = QHBoxLayout()
        save_button = QPushButton("Save source")
        save_button.clicked.connect(self.save_source)
        rebuild_button = QPushButton("Save + rebuild maps")
        rebuild_button.clicked.connect(self.save_and_rebuild)
        buttons.addWidget(save_button)
        buttons.addWidget(rebuild_button)
        self.status = QLabel("Source edits are not saved.")
        self.status.setWordWrap(True)
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setWidget(panel)
        scroll.setMinimumWidth(350)
        splitter.addWidget(scroll)
        splitter.setStretchFactor(0, 3)
        splitter.setStretchFactor(1, 1)
        root.addWidget(splitter, 1)
        root.addLayout(buttons)
        root.addWidget(self.status)

    def _populate_asset_palette(self):
        assets = set()
        for name, _label, _kind, _profile in self.data.maps:
            path = self.data.pack / "maps" / f"{name}.json"
            if path.exists():
                world = json.loads(path.read_text())
                assets.update(prop["asset"] for prop in world.get("objects", []))
        for name, meta in self.project.manifest.items():
            kind = meta.get("kind")
            if kind == "prop":
                assets.add(name)
            elif kind in {"tree", "forage", "magic_node"} and meta.get("state", "active") == "active":
                assets.add(name)
        self.prop_asset.clear()
        for name in sorted(assets):
            self.prop_asset.addItem(name.replace("_", " ").title(), name)

    def load_map(self, *_):
        name = self.map_choice.currentData()
        if not name:
            return
        if self.data.current and self.data.dirty and name != self.data.current["name"]:
            answer = QMessageBox.question(self, "Unsaved district", "Save this district before switching?",
                QMessageBox.StandardButton.Save | QMessageBox.StandardButton.Discard | QMessageBox.StandardButton.Cancel)
            if answer == QMessageBox.StandardButton.Save:
                if not self.save_source():
                    answer = QMessageBox.StandardButton.Cancel
            if answer == QMessageBox.StandardButton.Cancel:
                self.map_choice.blockSignals(True)
                self.map_choice.setCurrentIndex(self.map_choice.findData(self.data.current["name"]))
                self.map_choice.blockSignals(False)
                return
        self.data.load_map(name)
        self._populate_prop_slots()
        self._populate_tiles()
        self._populate_spawns()
        self._populate_placements()
        self.render_map()
        self.fit_map()
        self.status.setText("Editing source: " + str(self.data.current["config_path"].name))

    def _populate_tiles(self):
        world = self.data.current["world"]
        tier2 = world.get("terrain_set") == "tier2_upland"
        prefix = world["terrain_set"]+"_tile" if world.get("terrain_set","").startswith("tier3_") else "tier2_tile" if tier2 else "tile"
        self.tile_choice.clear()
        for tile in range(24):
            self.tile_choice.addItem(f"{tile:02d} · {prefix}_{tile:02d}", tile)

    def _populate_prop_slots(self):
        self.prop_slot.blockSignals(True)
        self.prop_slot.clear()
        for prop in self.data.current["world"]["objects"]:
            state = " · removed" if prop.get("disabled") else ""
            self.prop_slot.addItem(f"{prop['id']} · {prop['asset']}{state}", prop["id"])
        self.prop_slot.blockSignals(False)
        self._load_prop_slot()

    def _load_prop_slot(self, *_):
        if not self.data.current:
            return
        prop_id = self.prop_slot.currentData()
        prop = next((item for item in self.data.current["world"]["objects"]
                     if item["id"] == prop_id), None)
        if prop is None:
            return
        asset_index = self.prop_asset.findData(prop["asset"])
        if asset_index >= 0:
            self.prop_asset.setCurrentIndex(asset_index)
        self.prop_x.setValue(prop["x"])
        self.prop_y.setValue(prop["y"])

    def _populate_enemy_choices(self):
        selected = self.spawn_enemy.currentData()
        self.spawn_enemy.clear()
        definitions = sorted(self.data.enemy_definitions.items(), key=lambda item: item[1]["runtime_id"])
        for identifier, definition in definitions:
            role = "boss" if definition["boss"] else "monster"
            self.spawn_enemy.addItem(f"{definition['name']} · {role}", identifier)
        index = self.spawn_enemy.findData(selected)
        self.spawn_enemy.setCurrentIndex(index if index >= 0 else 0)

    def _populate_spawns(self):
        self.spawn_slot.blockSignals(True)
        self.spawn_slot.clear()
        for index, marker in enumerate(self.data.current["world"]["encounter_markers"]):
            self.spawn_slot.addItem(f"Spawn {index + 1} · {marker['enemy']}", index)
        self.spawn_slot.blockSignals(False)
        self.load_spawn()

    def load_spawn(self, *_):
        if not self.data.current:
            return
        slot = self.spawn_slot.currentData()
        if slot is None:
            return
        marker = self.data.current["world"]["encounter_markers"][slot]
        enemy_index = self.spawn_enemy.findData(marker.get("enemy", "wood_rat"))
        self.spawn_enemy.setCurrentIndex(max(0, enemy_index))
        self.spawn_x.setValue(marker["x"])
        self.spawn_y.setValue(marker["y"])
        self.spawn_level.setValue(marker.get("level_bonus", 0))
        self.spawn_activation.setValue(marker["activation_radius"])
        self.spawn_leash.setValue(marker["leash_radius"])

    def render_map(self):
        if not self.data.current:
            return
        world = copy.deepcopy(self.data.current["world"])
        scenery = compose_landscape(world, self.data.current["name"])
        scenic_profile = landscape_profile(self.data.current["name"])
        width, height = world["pixel_size"]
        prefix = world["terrain_set"]+"_tile" if world.get("terrain_set","").startswith("tier3_") else "tier2_tile" if world.get("terrain_set") == "tier2_upland" else "tile"
        image = Image.new("RGBA", (width, height), (10, 15, 12, 255))
        for index, tile in enumerate(scenery if scenery is not None else world["tile_ids"]):
            key = tile_asset(scenic_profile['theme'],tile,index%world['width'],index//world['width'],scenic_profile['seed']) if scenery is not None else f"{prefix}_{tile:02d}"
            sprite = self.project.images[key]
            image.alpha_composite(sprite, ((index % world["width"]) * world["tile_size"],
                                           (index // world["width"]) * world["tile_size"]))
        for prop in sorted(world["objects"], key=lambda item: item["y"]):
            if prop.get("disabled"):
                continue
            asset = visual_tree(prop["asset"], prop["x"], prop["y"], scenic_profile["seed"]) if scenic_profile else prop["asset"]
            meta = self.project.manifest[asset]
            image.alpha_composite(self.project.images[asset],
                                  (prop["x"] - meta["pivot"][0], prop["y"] - meta["pivot"][1]))
        self.scene.clear()
        self.scene.addPixmap(QPixmap.fromImage(ImageQt(image)))
        if self.show_grid.isChecked():
            pen = QPen(QColor(255, 255, 255, 45), .5)
            for cell in range(49):
                edge = cell * 16
                self.scene.addLine(edge, 0, edge, 768, pen)
                self.scene.addLine(0, edge, 768, edge, pen)
        for index, marker in enumerate(world["encounter_markers"]):
            radius = marker["activation_radius"]
            definition = self.data.enemy_definitions.get(marker.get("enemy"), {})
            pen = QPen(QColor("#ff6978" if definition.get("boss") else "#f0b75a"), 2)
            self.scene.addEllipse(marker["x"] - radius, marker["y"] - radius,
                                  radius * 2, radius * 2, pen)
            self.scene.addEllipse(marker["x"] - 4, marker["y"] - 4, 8, 8, pen)
        for resident, route in zip(self.data.current["profile"].get("residents", []),
                                   self.data.current["profile"].get("resident_patrols", [])):
            pen = QPen(QColor("#71d4ca"), 2)
            for start, end in zip(route, route[1:] + route[:1]):
                self.scene.addLine(*start, *end, pen)
            self.scene.addEllipse(resident[0]-4, resident[1]-4, 8, 8, pen)
        for index, placement in self.visible_placements():
            pen = QPen(QColor("#eddb60"), 2)
            self.scene.addRect(placement["x"]-5, placement["y"]-5, 10, 10, pen)
            label = self.scene.addText(placement["item"].replace("_", " "))
            label.setDefaultTextColor(QColor("#eddb60"))
            label.setPos(placement["x"]+6, placement["y"]-12)
        self._draw_selected_cell()

    def _draw_selected_cell(self):
        if not self.data.current:
            return
        column, row = self.selected_cell
        self.scene.addRect(column * 16, row * 16, 16, 16, QPen(QColor("#55e6d0"), 2))

    def fit_map(self):
        if self.scene.items():
            self.view.fitInView(self.scene.sceneRect(), Qt.AspectRatioMode.KeepAspectRatio)

    def map_clicked(self, x, y):
        world = self.data.current["world"]
        column, row = int(x // 16), int(y // 16)
        if not (0 <= column < world["width"] and 0 <= row < world["height"]):
            return
        self.selected_cell = (column, row)
        mode = self.tool_choice.currentText()
        x, y = column * 16 + 8, row * 16 + 8
        if mode == "Paint tile":
            self.data.set_tile(column, row, self.tile_choice.currentData())
            self.status.setText("Tile edit pending save.")
        elif mode in ("Place prop", "Move prop"):
            prop_id = self.prop_slot.currentData()
            selected = next(prop for prop in world["objects"] if prop["id"] == prop_id)
            asset = self.prop_asset.currentData() if mode == "Place prop" else selected["asset"]
            self.data.set_prop(prop_id, asset, x, y)
            self._populate_prop_slots()
            self.prop_slot.setCurrentIndex(self.prop_slot.findData(prop_id))
            self.status.setText(f"Updated {prop_id}; source edit pending save.")
        elif mode == "Place spawn":
            slot = self.spawn_slot.currentData()
            self.data.set_encounter(slot, x=x, y=y, enemy=self.spawn_enemy.currentData(),
                                    level_bonus=self.spawn_level.value(),
                                    activation_radius=self.spawn_activation.value(),
                                    leash_radius=self.spawn_leash.value())
            self.status.setText(f"Updated spawn {slot + 1}; source edit pending save.")
        elif mode == "Place item":
            self.apply_placement()
            return
        else:
            self._inspect_cell(column, row, x, y)
        self.render_map()

    def _inspect_cell(self, column, row, x, y):
        world = self.data.current["world"]
        index = row * world["width"] + column
        tile = world["tile_ids"][index]
        props = [prop for prop in world["objects"] if not prop.get("disabled")
                 and abs(prop["x"] - x) <= 12 and abs(prop["y"] - y) <= 12]
        markers = [marker for marker in world["encounter_markers"]
                   if (marker["x"] - x) ** 2 + (marker["y"] - y) ** 2 <= marker["activation_radius"] ** 2]
        details = [f"Cell ({column},{row})  tile {tile}"]
        details.extend(f"{prop['id']}: {prop['asset']} @ ({prop['x']},{prop['y']})" for prop in props)
        details.extend(f"Spawn {world['encounter_markers'].index(marker)+1}: {marker['enemy']}, "
                       f"level +{marker.get('level_bonus', 0)}" for marker in markers)
        self.cell_info.setText("\n".join(details))
        if props:
            index = self.prop_slot.findData(props[0]["id"])
            if index >= 0:
                self.prop_slot.setCurrentIndex(index)
        if markers:
            marker_index = world["encounter_markers"].index(markers[0])
            self.spawn_slot.setCurrentIndex(marker_index)
        tile_index = self.tile_choice.findData(tile)
        if tile_index >= 0:
            self.tile_choice.setCurrentIndex(tile_index)

    def paint_selected_tile(self):
        column, row = self.selected_cell
        self.data.set_tile(column, row, self.tile_choice.currentData())
        self.render_map()
        self.status.setText(f"Painted cell ({column},{row}); source edit pending save.")

    def apply_prop(self):
        prop_id = self.prop_slot.currentData()
        self.data.set_prop(prop_id, self.prop_asset.currentData(), self.prop_x.value(), self.prop_y.value())
        self._populate_prop_slots()
        self.prop_slot.setCurrentIndex(self.prop_slot.findData(prop_id))
        self.render_map()
        self.status.setText(f"Updated {prop_id}; source edit pending save.")

    def add_prop(self):
        column, row = self.selected_cell
        x, y = column * 16 + 8, row * 16 + 8
        try:
            prop_id = self.data.add_prop(self.prop_asset.currentData(), x, y)
        except ValueError as error:
            self.status.setText(str(error))
            return
        self._populate_prop_slots()
        self.prop_slot.setCurrentIndex(self.prop_slot.findData(prop_id))
        self.prop_x.setValue(x)
        self.prop_y.setValue(y)
        self.render_map()
        self.status.setText(f"Added {prop_id}; source edit pending save.")

    def remove_prop(self):
        prop_id = self.prop_slot.currentData()
        try:
            self.data.remove_prop(prop_id)
        except ValueError as error:
            self.status.setText(str(error))
            return
        self._populate_prop_slots()
        self.prop_slot.setCurrentIndex(self.prop_slot.findData(prop_id))
        self.render_map()
        self.status.setText(f"Removed {prop_id}; runtime slot preserved until save + rebuild.")

    def define_enemy_profile(self):
        self._edit_enemy_profile()

    def edit_enemy_profile(self):
        self._edit_enemy_profile(self.spawn_enemy.currentData())

    def _edit_enemy_profile(self, existing_id=None):
        existing = self.data.enemy_definitions.get(existing_id, {})
        dialog = QDialog(self)
        dialog.setWindowTitle("Edit enemy profile" if existing_id else "New enemy profile")
        form = QFormLayout(dialog)
        identifier = QLineEdit(existing_id or "")
        identifier.setPlaceholderText("e.g. bog_wyrm")
        identifier.setReadOnly(bool(existing_id))
        name = QLineEdit(existing.get("name", ""))
        name.setPlaceholderText("Display name")
        boss = QCheckBox("Use reusable boss brute behavior")
        boss.setChecked(existing.get("boss", True))
        rare_site = QCheckBox("Only spawn at rare boss sites")
        rare_site.setChecked(existing.get("rare_site_only", False))
        defaults = (
            ("Base HP", 1, 200, 70), ("HP per level", 0, 8, 4),
            ("Base damage", 1, 60, 5), ("Damage per step", 0, 20, 2),
            ("Levels per damage step", 1, 30, 4),
            ("Attack interval (ms)", 500, 10000, 2400),
        )
        values_by_key = ("hp_base", "hp_per_level", "damage_base", "damage_per_step",
                         "damage_step_levels", "attack_interval_ms")
        stats = []
        for (label, low, high, initial), key in zip(defaults, values_by_key):
            spin = QSpinBox()
            spin.setRange(low, high)
            spin.setValue(existing.get(key, initial))
            stats.append(spin)
            form.addRow(label, spin)
        form.insertRow(0, "ID", identifier)
        form.insertRow(1, "Name", name)
        form.insertRow(2, "Role", boss)
        form.insertRow(3, "Spawn rule", rare_site)
        buttons = QDialogButtonBox(QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel)
        buttons.accepted.connect(dialog.accept)
        buttons.rejected.connect(dialog.reject)
        form.addRow(buttons)
        if dialog.exec() != QDialog.DialogCode.Accepted:
            return
        try:
            profile = {
                "hp_base": stats[0].value(), "hp_per_level": stats[1].value(),
                "damage_base": stats[2].value(), "damage_per_step": stats[3].value(),
                "damage_step_levels": stats[4].value(), "attack_interval_ms": stats[5].value(),
                "boss": boss.isChecked(), "rare_site_only": rare_site.isChecked(),
            }
            if existing_id:
                enemy_id = self.data.update_enemy_definition(
                    existing_id, name.text().strip(), **profile)
            else:
                enemy_id = self.data.add_enemy_definition(
                    identifier.text().strip(), name.text().strip(), **profile)
        except ValueError as error:
            self.status.setText(str(error))
            return
        self._populate_enemy_choices()
        self.spawn_enemy.setCurrentIndex(self.spawn_enemy.findData(enemy_id))
        self.status.setText(f"Defined {enemy_id}; source edit pending save.")

    def apply_spawn(self):
        slot = self.spawn_slot.currentData()
        self.data.set_encounter(slot, x=self.spawn_x.value(), y=self.spawn_y.value(),
                                enemy=self.spawn_enemy.currentData(), level_bonus=self.spawn_level.value(),
                                activation_radius=self.spawn_activation.value(), leash_radius=self.spawn_leash.value())
        self.render_map()
        self.status.setText(f"Updated spawn {slot + 1}; source edit pending save.")

    def save_source(self):
        try:
            self.placement_data.save()
            self.data.save()
            self.status.setText(f"Saved source: {self.data.current['config_path'].name}")
            return True
        except Exception as error:
            self.status.setText("Save failed: " + str(error))
            return False

    def save_and_rebuild(self):
        if self.save_source():
            self.rebuildRequested.emit()

    def reload(self):
        if self.data.dirty or self.placement_data.dirty:
            return
        selected = self.map_choice.currentData()
        self.data.reload_catalog()
        self.placement_data.reload()
        self._populate_maps(selected)

    def discard_and_reload(self):
        if (self.data.dirty or self.placement_data.dirty) and QMessageBox.question(
                self, "Reload district", "Discard unsaved map and item-placement changes?") != QMessageBox.StandardButton.Yes:
            return
        selected = self.map_choice.currentData()
        self.data.current = None
        self.data.reload_catalog()
        self.placement_data.reload()
        self._populate_maps(selected)

    def visible_placements(self):
        chunk = self.data.current["world"].get("chunk", [0, 0])
        return [(index, row) for index, row in enumerate(self.placement_data.documents["Item Placements"])
                if row["chunk"] == chunk and not row["in_cave"]]

    def _populate_placements(self, selected=-1):
        self.placement_slot.blockSignals(True)
        self.placement_slot.clear()
        self.placement_slot.addItem("New placement", -1)
        for index, row in self.visible_placements():
            self.placement_slot.addItem(f"{row['item']} @ {row['x']},{row['y']}", index)
        self.placement_slot.setCurrentIndex(max(0, self.placement_slot.findData(selected)))
        self.placement_slot.blockSignals(False)
        self.load_placement()

    def load_placement(self, *_):
        index = self.placement_slot.currentData()
        if index is None or index < 0:
            return
        row = self.placement_data.documents["Item Placements"][index]
        self.placement_item.setCurrentText(row["item"])
        self.placement_amount.setValue(row["amount"])
        self.placement_respawn.setValue(row["respawn_ms"] // 1000)
        self.selected_cell = (row["x"] // 16, row["y"] // 16)

    def apply_placement(self):
        column, row = self.selected_cell
        placement = {"chunk": self.data.current["world"].get("chunk", [0, 0]),
                     "x": column*16+8, "y": row*16+8, "in_cave": False,
                     "item": self.placement_item.currentText(), "amount": self.placement_amount.value(),
                     "respawn_ms": self.placement_respawn.value()*1000}
        rows = self.placement_data.documents["Item Placements"]
        index = self.placement_slot.currentData()
        if index is None or index < 0:
            rows.append(placement)
            index = len(rows)-1
        else:
            rows[index] = placement
        self._populate_placements(index)
        self.render_map()
        self.status.setText("Item placement pending save")

    def remove_placement(self):
        index = self.placement_slot.currentData()
        if index is None or index < 0:
            return
        del self.placement_data.documents["Item Placements"][index]
        self._populate_placements()
        self.render_map()
        self.status.setText("Item removal pending save")

    def _populate_maps(self, selected=None):
        self.map_choice.blockSignals(True)
        self.map_choice.clear()
        for name, label, _kind, _profile in self.data.maps:
            self.map_choice.addItem(label, name)
        self._populate_asset_palette()
        self._populate_enemy_choices()
        index = self.map_choice.findData(selected)
        self.map_choice.setCurrentIndex(index if index >= 0 else 0)
        self.map_choice.blockSignals(False)
        self.load_map()