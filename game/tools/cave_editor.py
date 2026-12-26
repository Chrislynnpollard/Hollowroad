"""Visual authoring of cave terrain, geometry, resources and enemy slots."""

from __future__ import annotations

from copy import deepcopy

from PIL.ImageQt import ImageQt
from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QColor, QIcon, QPen, QPixmap, QBrush
from PySide6.QtWidgets import QCheckBox, QComboBox, QHBoxLayout, QLabel, QSpinBox, QGraphicsScene, QStyle

from cave_data import compile_layout, reachable_cells, validate_navigation, WIDTH, HEIGHT
from game_data_editor import GameDataWidget
from world_editor import WorldCanvas


class CaveCanvas(WorldCanvas):
    mapDragged = Signal(float, float)
    strokeFinished = Signal()

    def mouseMoveEvent(self, event):
        if event.buttons() & Qt.MouseButton.LeftButton:
            point = self.mapToScene(event.pos())
            self.mapDragged.emit(point.x(), point.y())
        super().mouseMoveEvent(event)

    def mouseReleaseEvent(self, event):
        super().mouseReleaseEvent(event)
        if event.button() == Qt.MouseButton.LeftButton:
            self.strokeFinished.emit()


class CaveBuilderWidget(GameDataWidget):
    def __init__(self, project, parent=None):
        self.project = project
        self.selected_cell = (23, 46)
        self.painting = False
        self.last_painted_cell = None
        self.stroke_has_edits = False
        self.draft_data = None
        self.validation_error = None
        self.source_marker = None
        super().__init__(project.root, parent)
        self.refresh_slots()
        self.render_map()
        self.fit_map()

    def _build_ui(self):
        super()._build_ui()
        self.preview_button.hide()
        self.scene = QGraphicsScene(self)
        self.view = CaveCanvas(self.scene)
        self.view.mapClicked.connect(self.map_clicked)
        self.view.mapDragged.connect(self.map_dragged)
        self.view.strokeFinished.connect(self.finish_stroke)
        splitter = self.tree.parentWidget()
        splitter.insertWidget(0, self.view)
        splitter.setStretchFactor(0, 5)
        splitter.setStretchFactor(1, 2)
        splitter.setStretchFactor(2, 2)
        splitter.setSizes([650, 290, 300])
        self.tree.setColumnWidth(0, 190)
        controls = QHBoxLayout()
        self.tool_choice = QComboBox()
        self.tool_choice.addItems(("Inspect", "Paint floor", "Paint wall", "Move selected"))
        self.tool_choice.currentTextChanged.connect(self.tool_changed)
        controls.addWidget(QLabel("Tool"))
        controls.addWidget(self.tool_choice)
        self.layer_choice = QComboBox()
        self.layer_choice.addItems(("Mushrooms", "Flint", "Props", "Enemies", "Entrance", "Ladder",
                                   "Bear", "Rooms", "Corridors", "Cracks", "Damp", "Items"))
        self.layer_choice.currentTextChanged.connect(self.refresh_slots)
        controls.addWidget(QLabel("Layer"))
        controls.addWidget(self.layer_choice)
        self.slot_choice = QComboBox()
        self.slot_choice.currentIndexChanged.connect(self.load_slot)
        controls.addWidget(self.slot_choice, 1)
        self.point_choice = QComboBox()
        self.point_choice.setMinimumContentsLength(17)
        self.point_choice.setSizeAdjustPolicy(QComboBox.SizeAdjustPolicy.AdjustToMinimumContentsLengthWithIcon)
        self.point_choice.currentIndexChanged.connect(self.select_source_point)
        controls.addWidget(self.point_choice)
        self.add_point_button = self.button("", QStyle.StandardPixmap.SP_FileDialogNewFolder, self.add_point)
        self.add_point_button.setToolTip("Insert vertex or passage bend at selected cell")
        self.remove_point_button = self.button("", QStyle.StandardPixmap.SP_TrashIcon, self.remove_point)
        self.remove_point_button.setToolTip("Remove selected vertex or passage point")
        controls.addWidget(self.add_point_button)
        controls.addWidget(self.remove_point_button)
        controls.addWidget(self.button("Fit", QStyle.StandardPixmap.SP_TitleBarMaxButton, self.fit_map))
        self.layout().insertLayout(1, controls)
        terrain = QHBoxLayout()
        self.variant_choice = QComboBox()
        for index, (name, asset) in enumerate((("Plain", "cave_floor_plain"), ("Pebbles", "cave_floor_pebbles"),
                                              ("Cracks", "cave_floor_cracks"), ("Damp", "cave_floor_damp"))):
            icon = QIcon(QPixmap.fromImage(ImageQt(self.project.images[asset])))
            self.variant_choice.addItem(icon, name, index)
        terrain.addWidget(QLabel("Floor"))
        terrain.addWidget(self.variant_choice)
        self.brush_size = QSpinBox()
        self.brush_size.setRange(1, 5)
        self.brush_size.setSuffix(" tiles")
        terrain.addWidget(QLabel("Brush"))
        terrain.addWidget(self.brush_size)
        self.prop_asset = QComboBox()
        for name in sorted(self.project.images):
            if name in {prop[0] for prop in self.store.documents["Cave Layout"]["props"]}:
                self.prop_asset.addItem(name)
        terrain.addWidget(QLabel("Prop"))
        terrain.addWidget(self.prop_asset, 1)
        self.corridor_width = QSpinBox()
        self.corridor_width.setRange(2, 8)
        terrain.addWidget(QLabel("Passage width"))
        terrain.addWidget(self.corridor_width)
        terrain.addWidget(self.button("Apply width", QStyle.StandardPixmap.SP_DialogApplyButton, self.apply_corridor_width))
        self.show_grid = QCheckBox("Grid")
        self.show_unreachable = QCheckBox("Unreachable")
        self.show_unreachable.setChecked(True)
        self.show_geometry = QCheckBox("Geometry")
        for check in (self.show_grid, self.show_unreachable, self.show_geometry):
            check.toggled.connect(self.render_map)
            terrain.addWidget(check)
        self.layout().insertLayout(2, terrain)

    def filter_tree(self, *_):
        super().filter_tree()
        for index in range(self.tree.topLevelItemCount()):
            item = self.tree.topLevelItem(index)
            name, _path = item.data(0, Qt.ItemDataRole.UserRole)
            if name not in ("Cave Layout", "Cave Spawns", "Gameplay", "Item Placements"):
                item.setHidden(True)
            if name == "Gameplay":
                for child_index in range(item.childCount()):
                    child = item.child(child_index)
                    if child.data(0, Qt.ItemDataRole.UserRole)[1] != ["cave"]:
                        child.setHidden(True)

    def layer_rows(self):
        layer = self.layer_choice.currentText()
        mapping = {"Mushrooms": "mushrooms", "Flint": "flint", "Props": "props", "Rooms": "rooms",
                   "Corridors": "corridors", "Cracks": "crack_patches", "Damp": "damp_patches"}
        if layer in mapping:
            key = mapping[layer]
            return "Cave Layout", [key], self.store.documents["Cave Layout"][key]
        if layer == "Enemies":
            return "Cave Spawns", [], self.store.documents["Cave Spawns"]
        if layer == "Items":
            return "Item Placements", [], self.store.documents["Item Placements"]
        if layer == "Bear":
            return "Gameplay", ["cave"], []
        key = "entrance" if layer == "Entrance" else "ladder"
        return "Cave Layout", [key], []

    def load_field(self, *_):
        super().load_field()
        if hasattr(self, "layer_choice"):
            structural = self.layer_choice.currentText() in ("Props", "Rooms", "Corridors", "Cracks", "Damp", "Items")
            self.add_button.setEnabled(structural)
            self.remove_button.setEnabled(structural and self.slot_choice.currentData() is not None)

    def refresh_slots(self, *_):
        if not hasattr(self, "slot_choice"):
            return
        selected = self.slot_choice.currentData()
        name, path, rows = self.layer_rows()
        layer = self.layer_choice.currentText()
        self.slot_choice.blockSignals(True)
        self.slot_choice.clear()
        for index, row in enumerate(rows):
            if layer == "Items" and not row["in_cave"]:
                continue
            label = row.get("name", str(index+1)) if isinstance(row, dict) else str(index+1)
            self.slot_choice.addItem(label, index)
        if not rows:
            self.slot_choice.addItem(layer, None)
        self.slot_choice.setCurrentIndex(max(0, self.slot_choice.findData(selected)))
        self.slot_choice.blockSignals(False)
        structural = layer in ("Props", "Rooms", "Corridors", "Cracks", "Damp", "Items")
        self.add_button.setEnabled(structural)
        self.remove_button.setEnabled(structural and self.slot_choice.currentData() is not None)
        self.load_slot()

    def load_slot(self, *_):
        if not hasattr(self, "point_choice"):
            return
        name, path, rows = self.layer_rows()
        index = self.slot_choice.currentData()
        layer = self.layer_choice.currentText()
        if layer == "Props" and index is not None:
            self.prop_asset.setCurrentText(rows[index][0])
        self.point_choice.blockSignals(True)
        self.point_choice.clear()
        if layer in ("Rooms", "Corridors") and index is not None:
            key = "polygon" if layer == "Rooms" else "points"
            for point_index, point in enumerate(rows[index][key]):
                self.point_choice.addItem(f"Point {point_index+1}: {point[0]},{point[1]}", point_index)
            if layer == "Corridors":
                self.corridor_width.setValue(rows[index]["width"])
        self.point_choice.setEnabled(self.point_choice.count() > 0)
        self.add_point_button.setEnabled(layer in ("Rooms", "Corridors") and index is not None)
        self.remove_point_button.setEnabled(self.point_choice.count() > (3 if layer == "Rooms" else 2))
        self.point_choice.blockSignals(False)
        self.select_source_point()

    def source_selection(self):
        name, path, _rows = self.layer_rows()
        index = self.slot_choice.currentData()
        layer = self.layer_choice.currentText()
        if index is not None:
            path = path+[index]
            if layer in ("Rooms", "Corridors"):
                path += ["polygon" if layer == "Rooms" else "points", self.point_choice.currentData() or 0]
        elif layer in ("Mushrooms", "Flint", "Props", "Rooms", "Corridors", "Enemies", "Cracks", "Damp", "Items"):
            return name, path
        return name, path

    def select_source_point(self, *_):
        if not hasattr(self, "layer_choice"):
            return
        selection = self.source_selection()
        for item in self._items():
            if item.data(0, Qt.ItemDataRole.UserRole) == selection:
                self.tree.setCurrentItem(item)
                self.tree.scrollToItem(item)
                break
        self.draw_source_selection()

    def draw_source_selection(self):
        if self.source_marker is not None:
            self.scene.removeItem(self.source_marker)
            self.source_marker = None
        try:
            layer = self.layer_choice.currentText()
            name, path = self.source_selection()
            value = self.store.value(name, path)
            if layer == "Bear":
                x, y = value["CAVE_BEAR_X"], value["CAVE_BEAR_Y"]
            elif layer in ("Enemies", "Items"):
                x, y = value["x"], value["y"]
            else:
                x, y = value[1:3] if layer == "Props" else value[:2]
                x, y = x*16, y*16
                if layer != "Rooms":
                    x, y = x+8, y+8
            self.source_marker = self.scene.addEllipse(x-7, y-7, 14, 14, QPen(QColor("#f5f7ef"), 2))
            self.source_marker.setZValue(100)
            self.source_marker.setToolTip(f"{layer}: {self.slot_choice.currentText()}")
        except (ValueError, KeyError, TypeError, IndexError):
            return

    def tool_changed(self, *_):
        self.finish_stroke()
        painting = self.tool_choice.currentText() in ("Paint floor", "Paint wall")
        self.view.setDragMode(self.view.DragMode.NoDrag if painting else self.view.DragMode.ScrollHandDrag)

    def map_clicked(self, x, y):
        column, row = int(x//16), int(y//16)
        if not (0 <= column < WIDTH and 0 <= row < HEIGHT):
            return
        self.selected_cell = column, row
        mode = self.tool_choice.currentText()
        if mode in ("Paint floor", "Paint wall"):
            self.painting = True
            self.stroke_has_edits = False
            self.paint_cell(column, row, merge=False)
        elif mode == "Move selected":
            self.move_selected(column, row)
        else:
            self.inspect_cell(column, row)

    def map_dragged(self, x, y):
        column, row = int(x//16), int(y//16)
        if self.painting and 0 <= column < WIDTH and 0 <= row < HEIGHT:
            self.paint_cell(column, row, merge=True)

    def finish_stroke(self):
        self.painting = False
        self.last_painted_cell = None
        self.stroke_has_edits = False

    def paint_cell(self, x, y, merge):
        if (x, y) == self.last_painted_cell:
            return
        size = self.brush_size.value()
        cells = [(x+dx, y+dy) for dy in range(size) for dx in range(size)
                 if 0 <= x+dx < WIDTH and 0 <= y+dy < HEIGHT]
        before = self.store.documents["Cave Layout"]["tile_overrides"]
        self.store.set_cave_tiles(cells, self.tool_choice.currentText() == "Paint floor",
                      self.variant_choice.currentData(), merge=merge and self.stroke_has_edits)
        self.stroke_has_edits |= before != self.store.documents["Cave Layout"]["tile_overrides"]
        self.last_painted_cell = x, y
        self.update_history_controls()
        self.render_map()

    def move_selected(self, x, y):
        name, path = self.source_selection()
        layer = self.layer_choice.currentText()
        try:
            if layer == "Bear":
                cave = deepcopy(self.store.documents["Gameplay"]["cave"])
                cave.update(CAVE_BEAR_X=float(x*16+8), CAVE_BEAR_Y=float(y*16+8))
                self.store.set_value("Gameplay", ["cave"], cave)
            elif layer in ("Enemies", "Items"):
                if self.slot_choice.currentData() is None:
                    raise ValueError("select a placement first")
                value = deepcopy(self.store.value(name, path))
                value.update(x=x*16+8, y=y*16+8)
                self.store.set_value(name, path, value)
            elif layer == "Props":
                if self.slot_choice.currentData() is None:
                    raise ValueError("select a prop first")
                self.store.set_value(name, path, [self.prop_asset.currentText(), x, y])
            elif layer in ("Cracks", "Damp"):
                value = self.store.value(name, path)
                self.store.set_value(name, path, [x, y, value[2]])
            else:
                self.store.set_value(name, path, [x, y])
            self.after_edit()
        except (ValueError, KeyError, TypeError, IndexError) as error:
            self.status.setText(str(error))

    def inspect_cell(self, x, y):
        name, path, rows = self.layer_rows()
        layer = self.layer_choice.currentText()
        for index, value in enumerate(rows):
            if layer == "Items" and not value["in_cave"]:
                continue
            if layer in ("Rooms", "Corridors"):
                points = value["polygon" if layer == "Rooms" else "points"]
                found = next((point_index for point_index, point in enumerate(points) if point == [x, y]), None)
                if found is not None:
                    self.slot_choice.setCurrentIndex(self.slot_choice.findData(index))
                    self.point_choice.setCurrentIndex(found)
                    return
            else:
                point = [value["x"]//16, value["y"]//16] if isinstance(value, dict) else value[1:] if layer == "Props" else value[:2]
                if point == [x, y]:
                    self.slot_choice.setCurrentIndex(self.slot_choice.findData(index))
                    self.select_source_point()
                    return
        self.status.setText(f"Cell {x},{y}")

    def add_row(self):
        layer = self.layer_choice.currentText()
        name, path, rows = self.layer_rows()
        x, y = self.selected_cell
        if layer == "Props":
            row = [self.prop_asset.currentText(), x, y]
        elif layer == "Rooms":
            left, top = min(x, 44), min(y, 44)
            row = {"name": f"room_{len(rows)+1}", "polygon": [[left, top], [left+4, top], [left+4, top+4], [left, top+4]]}
        elif layer == "Corridors":
            row = {"width": self.corridor_width.value(), "points": [[min(x, 44), min(y, 44)], [min(x, 44)+2, min(y, 44)]]}
        elif layer in ("Cracks", "Damp"):
            row = [x, y, 2]
        elif layer == "Items":
            row = {"chunk": [0, 0], "x": x*16+8, "y": y*16+8, "item": "APPLE", "amount": 1,
                   "respawn_ms": 60000, "in_cave": True}
        else:
            self.status.setText("This layer has fixed runtime slots")
            return
        self.store.edit_row(name, path, len(rows), row)
        self.after_edit()
        self.slot_choice.setCurrentIndex(self.slot_choice.findData(len(rows)-1))

    def remove_row(self):
        name, path, _rows = self.layer_rows()
        index = self.slot_choice.currentData()
        if index is None:
            return
        try:
            self.store.edit_row(name, path, index)
            self.after_edit()
        except ValueError as error:
            self.status.setText(str(error))

    def apply_corridor_width(self):
        if self.layer_choice.currentText() != "Corridors" or self.slot_choice.currentData() is None:
            return
        self.store.set_value("Cave Layout", ["corridors", self.slot_choice.currentData(), "width"],
                             self.corridor_width.value())
        self.after_edit()

    def add_point(self):
        layer = self.layer_choice.currentText()
        if layer not in ("Rooms", "Corridors") or self.slot_choice.currentData() is None:
            return
        key = "polygon" if layer == "Rooms" else "points"
        path = ["rooms" if layer == "Rooms" else "corridors", self.slot_choice.currentData(), key]
        points = deepcopy(self.store.value("Cave Layout", path))
        point = list(self.selected_cell)
        if point in points:
            self.status.setText("That point is already part of the shape")
            return
        selected = self.point_choice.currentData() or 0
        if layer == "Rooms":
            points.insert(selected+1, point)
        else:
            start = points[selected]
            route = [start, [point[0], start[1]], point]
            if selected+1 < len(points):
                end = points[selected+1]
                route += [[end[0], point[1]], end]
            compact = []
            for value in route:
                if not compact or compact[-1] != value:
                    compact.append(value)
            points[selected:selected+2] = compact
        if len(points) > 128:
            self.status.setText("Shape vertex capacity is 128")
            return
        self.store.set_value("Cave Layout", path, points)
        self.after_edit()
        self.point_choice.setCurrentIndex(min(selected+1, self.point_choice.count()-1))

    def remove_point(self):
        layer = self.layer_choice.currentText()
        if layer not in ("Rooms", "Corridors") or self.slot_choice.currentData() is None:
            return
        key = "polygon" if layer == "Rooms" else "points"
        path = ["rooms" if layer == "Rooms" else "corridors", self.slot_choice.currentData(), key]
        points = deepcopy(self.store.value("Cave Layout", path))
        if len(points) <= (3 if layer == "Rooms" else 2):
            return
        del points[self.point_choice.currentData() or 0]
        if layer == "Corridors" and any(start[0] != end[0] and start[1] != end[1] for start, end in zip(points, points[1:])):
            self.status.setText("Removing this bend would make a diagonal passage")
            return
        self.store.set_value("Cave Layout", path, points)
        self.after_edit()

    def save_source(self):
        saved = super().save_source()
        if saved:
            status = self.status.text()
            self.refresh_slots()
            self.render_map()
            self.status.setText(status)
        return saved

    def after_edit(self):
        selection = self.selection()
        self.populate(selection)
        self.refresh_slots()
        self.render_map()

    def apply_field(self):
        super().apply_field()
        self.refresh_slots()
        self.render_map()

    def undo_edit(self):
        super().undo_edit()
        self.refresh_slots()
        self.render_map()

    def redo_edit(self):
        super().redo_edit()
        self.refresh_slots()
        self.render_map()

    def revert_field(self):
        super().revert_field()
        self.refresh_slots()
        self.render_map()

    def request_reload(self):
        super().request_reload()
        self.refresh_slots()
        self.render_map()

    def reload(self):
        super().reload()
        self.refresh_slots()
        self.render_map()

    def fit_map(self):
        self.view.fitInView(self.scene.sceneRect(), Qt.AspectRatioMode.KeepAspectRatio)

    def render_map(self, *_):
        try:
            data = compile_layout(self.store.documents["Cave Layout"], self.project.manifest, check_placements=False,
                                  rules=self.store.documents["Gameplay"])
            image = self.project.map_image("cave", data)
        except (ValueError, KeyError, TypeError, IndexError) as error:
            self.validation_error = str(error)
            self.status.setText("Invalid draft: " + str(error))
            return
        self.draft_data = data
        self.scene.clear()
        self.source_marker = None
        self.scene.addPixmap(QPixmap.fromImage(ImageQt(image)))
        self.scene.setSceneRect(0, 0, 768, 768)
        reached = reachable_cells(data)
        if self.show_unreachable.isChecked():
            for index, tile in enumerate(data["tiles"]):
                x, y = index % WIDTH, index // WIDTH
                if tile and (x, y) not in reached:
                    self.scene.addRect(x*16, y*16, 16, 16, QPen(Qt.PenStyle.NoPen), QBrush(QColor(220, 55, 60, 130)))
        if self.show_grid.isChecked():
            pen = QPen(QColor(255, 255, 255, 40), .5)
            for position in range(0, 769, 16):
                self.scene.addLine(position, 0, position, 768, pen)
                self.scene.addLine(0, position, 768, position, pen)
        if self.show_geometry.isChecked():
            for room in self.store.documents["Cave Layout"]["rooms"]:
                points = room["polygon"]
                for start, end in zip(points, points[1:]+points[:1]):
                    self.scene.addLine(start[0]*16, start[1]*16, end[0]*16, end[1]*16, QPen(QColor("#66cfba"), 2))
            for corridor in self.store.documents["Cave Layout"]["corridors"]:
                for start, end in zip(corridor["points"], corridor["points"][1:]):
                    self.scene.addLine(start[0]*16+8, start[1]*16+8, end[0]*16+8, end[1]*16+8,
                                       QPen(QColor("#d9b866"), 2))
        def marker(x, y, label, color):
            self.scene.addEllipse(x-4, y-4, 8, 8, QPen(QColor(color), 2))
            text = self.scene.addText(label)
            text.setDefaultTextColor(QColor(color))
            text.setPos(x+5, y-12)
        for index, spawn in enumerate(self.store.documents["Cave Spawns"]):
            marker(spawn["x"], spawn["y"], f"E{index+1} L{spawn['level']}", "#ed7e80")
        cave = self.store.documents["Gameplay"]["cave"]
        marker(cave["CAVE_BEAR_X"], cave["CAVE_BEAR_Y"], "Bear", "#e59c62")
        marker(*data["entrance"], "Entry", "#76c9e8")
        marker(*data["ladder"], "Ladder", "#76c9e8")
        for row in self.store.documents["Item Placements"]:
            if row["in_cave"]:
                marker(row["x"], row["y"], row["item"].replace("_", " "), "#e6d66b")
        x, y = self.selected_cell
        self.scene.addRect(x*16, y*16, 16, 16, QPen(QColor("#f1f3eb"), 2))
        self.draw_source_selection()
        try:
            validate_navigation(data, self.store.documents["Cave Spawns"], self.store.documents["Gameplay"],
                                self.store.documents["Item Placements"])
            self.validation_error = None
            self.status.setText(f"Draft: {len(reached)} connected floor cells" + (" | Unsaved changes" if self.store.dirty else ""))
        except ValueError as error:
            self.validation_error = str(error)
            self.status.setText("Invalid draft: " + str(error))