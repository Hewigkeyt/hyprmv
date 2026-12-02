import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQuick.Window

ApplicationWindow {
    id: root
    width: 1120; height: 760
    minimumWidth: 720; minimumHeight: 480
    visible: true
    title: viewer.browseMode ? "Browse — HyprMV" : (viewer.hasImage ? viewer.displayName + " — HyprMV" : "HyprMV")
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint

    QtObject {
        id: theme
        readonly property string name: viewer.themeName
        readonly property color base: name === "Catppuccin Mocha" ? "#1e1e2e" : name === "Nord" ? "#2e3440" : name === "Dracula" ? "#282a36" : name === "Gruvbox Dark" ? "#282828" : "#2d2a2e"
        readonly property color mantle: name === "Catppuccin Mocha" ? "#181825" : name === "Nord" ? "#242933" : name === "Dracula" ? "#21222c" : name === "Gruvbox Dark" ? "#1d2021" : "#221f22"
        readonly property color surface: name === "Catppuccin Mocha" ? "#313244" : name === "Nord" ? "#3b4252" : name === "Dracula" ? "#44475a" : name === "Gruvbox Dark" ? "#3c3836" : "#403e41"
        readonly property color elevated: name === "Catppuccin Mocha" ? "#45475a" : name === "Nord" ? "#4c566a" : name === "Dracula" ? "#6272a4" : name === "Gruvbox Dark" ? "#504945" : "#5b585c"
        readonly property color text: name === "Catppuccin Mocha" ? "#cdd6f4" : name === "Nord" ? "#eceff4" : name === "Dracula" ? "#f8f8f2" : name === "Gruvbox Dark" ? "#ebdbb2" : "#fcfcfa"
        readonly property color muted: name === "Catppuccin Mocha" ? "#7f849c" : name === "Nord" ? "#81a1c1" : name === "Dracula" ? "#6272a4" : name === "Gruvbox Dark" ? "#a89984" : "#a9a7a9"
        readonly property color accent: name === "Catppuccin Mocha" ? "#89b4fa" : name === "Nord" ? "#88c0d0" : name === "Dracula" ? "#bd93f9" : name === "Gruvbox Dark" ? "#fabd2f" : "#ff6188"
        readonly property color hover: surface
        readonly property color pressed: elevated
        readonly property color danger: name === "Nord" ? "#bf616a" : name === "Gruvbox Dark" ? "#fb4934" : "#ff6188"
    }

    property real zoom: 1.0
    property bool fitMode: true
    property string sidePanel: ""
    property bool cropMode: false
    property string lastImageUrl: ""
    property bool colorAdjusting: false
    property int activeColorPreview: -1

    function clearColorPreview() {
        activeColorPreview = -1
        for (let i = 0; i < colorPreviews.count; ++i)
            colorPreviews.itemAt(i).source = ""
    }
    onSidePanelChanged: if (sidePanel !== "tools") colorAdjusting = false
    onColorAdjustingChanged: {
        colorPreviewTimer.stop()
        clearColorPreview()
        brightnessSlider.value = 0
        contrastSlider.value = 0
        saturationSlider.value = 0
    }

    Timer {
        id: colorPreviewTimer
        interval: 32
        onTriggered: {
            const b = brightnessSlider.value
            const c = contrastSlider.value
            const s = saturationSlider.value
            if (b || c || s) {
                const next = root.activeColorPreview === 0 ? 1 : 0
                const preview = colorPreviews.itemAt(next)
                preview.source = viewer.colorPreview(b, c, s)
                if (preview.status === Image.Ready)
                    root.activeColorPreview = next
            } else {
                root.clearColorPreview()
            }
        }
    }
    property bool filmstripReady: false
    readonly property bool gifSelected: viewer.hasImage && /\.gif$/i.test(viewer.currentPath)
    property bool gifPaused: false
    property string lastBrowsePath: ""

    Timer {
        id: neighborDelay
        interval: 450
        onTriggered: {
            if (!viewer.browseMode && imageItem.status === Image.Ready)
                neighborImage.source = viewer.nextPreloadUrl()
        }
    }
    readonly property bool hasUnsavedEdits: viewer.dirty || viewer.rotation !== 0 || viewer.mirrored
    property var pendingNavigation: null
    property bool closingAfterConfirmation: false

    function protectEdits(action) {
        if (viewer.saving) return
        if (!hasUnsavedEdits) {
            action()
            return
        }
        pendingNavigation = action
        unsavedDialog.open()
    }

    function continueNavigation() {
        const action = pendingNavigation
        pendingNavigation = null
        unsavedDialog.close()
        if (action) action()
    }

    onClosing: function(event) {
        if (viewer.saving) {
            event.accepted = false
            return
        }
        if (!closingAfterConfirmation && hasUnsavedEdits) {
            event.accepted = false
            protectEdits(function() {
                closingAfterConfirmation = true
                root.close()
            })
        }
    }
    property bool cropAspectLocked: false
    property real cropAspect: 1.0

    function resetView() { zoom = 1.0; fitMode = true; flick.contentX = 0; flick.contentY = 0 }
    function zoomBy(factor) { fitMode = false; zoom = Math.max(0.05, Math.min(16, zoom * factor)) }
    function actualSize() { fitMode = false; zoom = 1.0; flick.contentX = 0; flick.contentY = 0 }
    function toggleFullscreen() { visibility = visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen }
    function translucent(color) { return Qt.rgba(color.r, color.g, color.b, viewer.windowOpacity) }
    function startCrop() {
        if (imageItem.status !== Image.Ready) return
        cropMode = true
        cropAspectLocked = false
        sidePanel = ""
        Qt.callLater(cropLayer.resetSelection)
    }
    function applyCrop() {
        if (!cropLayer.visible || imageItem.width <= 0 || imageItem.height <= 0) return
        const a = cropLayer.mapToItem(imageItem, cropRect.x, cropRect.y)
        const b = cropLayer.mapToItem(imageItem, cropRect.x + cropRect.width, cropRect.y + cropRect.height)
        const sx = imageItem.sourceSize.width / imageItem.width
        const sy = imageItem.sourceSize.height / imageItem.height
        const left = Math.round(Math.min(a.x, b.x) * sx)
        const top = Math.round(Math.min(a.y, b.y) * sy)
        const right = Math.round(Math.max(a.x, b.x) * sx)
        const bottom = Math.round(Math.max(a.y, b.y) * sy)
        if (viewer.crop(left, top, right - left, bottom - top))
            cropMode = false
    }

    Connections {
        target: viewer
        function onSavingChanged() {
            if (viewer.saving) savingPopup.open()
            else savingPopup.close()
        }
        function onSaveFinished(success) {
            if (success && unsavedDialog.visible && root.pendingNavigation)
                root.continueNavigation()
        }
        function onImageCollectionOpening() { root.filmstripReady = false }
        function onFilesChanged() {
            if (imageItem.status === Image.Ready) neighborDelay.restart()
        }
        function onCurrentChanged() {
            root.colorAdjusting = false
            if (infoList.visible) viewer.requestMetadata()
            if (root.lastImageUrl !== viewer.currentUrl) {
                root.cropMode = false
                root.gifPaused = false
                root.lastImageUrl = viewer.currentUrl
                root.resetView()
            }
        }
        function onError(message) { errorDialog.text = message; errorDialog.open() }
        function onBrowseChanged() {
            if (viewer.browseMode) {
                neighborDelay.stop()
                neighborImage.source = ""
                if (root.lastBrowsePath !== viewer.browsePath) {
                    root.lastBrowsePath = viewer.browsePath
                    browseFilter.clear()
                }
                if (!browseFilter.activeFocus) browser.forceActiveFocus()
            } else if (imageItem.status === Image.Ready) {
                neighborDelay.restart()
            }
        }
    }

    Shortcut { sequence: "Left"; enabled: !viewer.saving && !viewer.browseMode; onActivated: root.protectEdits(() => viewer.previous()) }
    Shortcut { sequence: "Right"; enabled: !viewer.saving && !viewer.browseMode; onActivated: root.protectEdits(() => viewer.next()) }
    Shortcut { sequence: "Space"; enabled: !viewer.saving && !viewer.browseMode; onActivated: root.protectEdits(() => viewer.next()) }
    Shortcut { sequence: "F11"; enabled: !viewer.saving; onActivated: root.toggleFullscreen() }
    Shortcut { sequence: "Escape"; enabled: !viewer.saving; onActivated: root.visibility === Window.FullScreen ? root.toggleFullscreen() : root.close() }
    Shortcut { sequence: "Ctrl+O"; enabled: !viewer.saving; onActivated: openDialog.open() }
    Shortcut { sequence: "Ctrl+Shift+S"; enabled: !viewer.saving; onActivated: saveDialog.open() }
    Shortcut { sequence: "Ctrl+C"; enabled: !viewer.saving; onActivated: viewer.copyImage() }
    Shortcut { sequence: "Delete"; enabled: !viewer.saving; onActivated: trashDialog.open() }
    Shortcut { sequence: "Ctrl++"; enabled: !viewer.saving; onActivated: root.zoomBy(1.2) }
    Shortcut { sequence: "Ctrl+-"; enabled: !viewer.saving; onActivated: root.zoomBy(1 / 1.2) }
    Shortcut { sequence: "Ctrl+0"; enabled: !viewer.saving; onActivated: root.resetView() }
    Shortcut { sequence: "R"; enabled: !viewer.saving; onActivated: viewer.rotateRight() }
    Shortcut { sequence: "Shift+R"; enabled: !viewer.saving; onActivated: viewer.rotateLeft() }
    Shortcut { sequence: "I"; enabled: !viewer.saving; onActivated: root.sidePanel = root.sidePanel === "info" ? "" : "info" }
    Shortcut { sequence: "Ctrl+Z"; enabled: !viewer.saving; onActivated: viewer.undo() }
    Shortcut { sequence: "Ctrl+Shift+Z"; enabled: !viewer.saving; onActivated: viewer.redo() }
    Shortcut { sequence: "Ctrl+S"; enabled: !viewer.saving; onActivated: if (root.hasUnsavedEdits) overwriteDialog.open() }

    background: Rectangle { color: root.translucent(theme.base); radius: root.visibility === Window.FullScreen ? 0 : 12; border.color: theme.elevated }

    ColumnLayout {
        anchors.fill: parent; spacing: 0

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 52
            color: root.translucent(theme.mantle)
            DragHandler { target: null; onActiveChanged: if (active) root.startSystemMove() }
            RowLayout {
                anchors.fill: parent; anchors.margins: 7; spacing: 3
                HyprToolButton { iconName: viewer.browseMode ? "go-up" : "go-previous"; tip: viewer.browseMode ? "Parent folder" : "Previous (Left)"; enabled: viewer.browseMode || viewer.hasImage; onClicked: viewer.browseMode ? viewer.browseUp() : root.protectEdits(() => viewer.previous()) }
                HyprToolButton { iconName: viewer.browseMode ? "go-home" : "go-next"; tip: viewer.browseMode ? "Pictures" : "Next (Right)"; enabled: viewer.browseMode || viewer.hasImage; onClicked: viewer.browseMode ? viewer.openBrowse("") : root.protectEdits(() => viewer.next()) }
                Rectangle {
                    Layout.preferredWidth: modeRow.implicitWidth + 6
                    Layout.preferredHeight: 38
                    radius: 9; color: theme.base; border.color: theme.surface
                    Row {
                        id: modeRow; anchors.centerIn: parent; spacing: 2
                        ModeTab {
                            text: "Browse"; selected: viewer.browseMode
                            onClicked: if (!viewer.browseMode) root.protectEdits(() => viewer.returnToBrowse())
                        }
                        ModeTab {
                            text: "View"; selected: !viewer.browseMode
                            enabled: !viewer.browseMode || viewer.browseHasImages
                            onClicked: viewer.viewBrowseFolder()
                        }
                    }
                }
                Item { Layout.fillWidth: true }
                Label { text: viewer.browseMode ? viewer.browsePath : viewer.displayName; color: theme.text; elide: Text.ElideMiddle; Layout.maximumWidth: 430 }
                Label { visible: root.hasUnsavedEdits; text: "edited"; color: theme.accent; font.pixelSize: 11 }
                Item { Layout.fillWidth: true }
                HyprToolButton {
                    visible: !viewer.browseMode && root.gifSelected && !viewer.dirty
                    enabled: gifImage.status === Image.Ready && gifImage.frameCount > 1
                    iconName: gifImage.playing && !gifImage.paused ? "media-playback-pause" : "media-playback-start"
                    tip: gifImage.playing && !gifImage.paused ? "Pause GIF" : "Play GIF"
                    onClicked: {
                        if (!gifImage.playing) {
                            gifImage.currentFrame = 0
                            gifImage.playing = true
                            root.gifPaused = false
                        } else {
                            root.gifPaused = !root.gifPaused
                        }
                    }
                }
                HyprToolButton {
                    visible: !viewer.browseMode && root.gifSelected && !viewer.dirty
                    enabled: gifImage.status === Image.Ready && gifImage.frameCount > 1
                    iconName: "object-rotate-right"; tip: "Restart GIF"
                    onClicked: {
                        gifImage.currentFrame = 0
                        gifImage.playing = true
                        root.gifPaused = false
                    }
                }
                HyprToolButton { iconName: "document-properties"; tip: "Information (I)"; enabled: !viewer.browseMode; checkable: true; checked: root.sidePanel === "info"; onClicked: root.sidePanel = root.sidePanel === "info" ? "" : "info" }
                HyprToolButton { iconName: "applications-system"; tip: "Tools"; enabled: !viewer.browseMode; checkable: true; checked: root.sidePanel === "tools"; onClicked: root.sidePanel = root.sidePanel === "tools" ? "" : "tools" }
                HyprToolButton { iconName: "settings"; tip: "Appearance settings"; onClicked: appearanceDialog.open() }
            }
        }

        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 0
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; color: root.translucent(theme.base)
                Text {
                    anchors.centerIn: parent; visible: !viewer.hasImage && !viewer.browseMode
                    text: "Drop an image here\nor press Ctrl+O"; color: theme.muted
                    horizontalAlignment: Text.AlignHCenter; font.pixelSize: 22; lineHeight: 1.5
                }
                DropArea {
                    anchors.fill: parent
                    onDropped: drop => {
                        if (!drop.hasUrls) return
                        const urls = Array.from(drop.urls)
                        root.protectEdits(() => urls.length === 1 ? viewer.open(urls[0]) : viewer.openMany(urls))
                    }
                }
                TextField {
                    id: browseFilter
                    visible: viewer.browseMode
                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
                    anchors.margins: 18
                    placeholderText: "Filter files and folders"
                    placeholderTextColor: theme.muted
                    color: theme.text; selectionColor: theme.accent
                    background: Rectangle { radius: 8; color: theme.mantle; border.color: theme.elevated }
                    onAccepted: browser.forceActiveFocus()
                    Keys.onDownPressed: browser.forceActiveFocus()
                }
                GridView {
                    id: browser
                    anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                    anchors.top: browseFilter.bottom; anchors.margins: 18
                    visible: viewer.browseMode; clip: true
                    cellWidth: 152; cellHeight: 142
                    model: {
                        const entries = viewer.browseEntries
                        const query = browseFilter.text.trim().toLowerCase()
                        return query ? entries.filter(entry => entry.name.toLowerCase().includes(query)) : entries
                    }
                    function openEntry(entry) {
                        if (entry.isDir) viewer.openBrowse(entry.path)
                        else viewer.openBrowseImage(entry.path)
                    }
                    onModelChanged: currentIndex = count > 0 ? 0 : -1
                    keyNavigationEnabled: true
                    activeFocusOnTab: true
                    highlightMoveDuration: 100
                    highlight: Rectangle { radius: 9; color: "transparent"; border.width: 2; border.color: theme.accent }
                    ScrollBar.vertical: ScrollBar {}
                    Component.onCompleted: if (visible) forceActiveFocus()
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                            if (currentIndex >= 0 && currentIndex < model.length) openEntry(model[currentIndex])
                            event.accepted = true
                        } else if (event.key === Qt.Key_Backspace) {
                            viewer.browseUp()
                            event.accepted = true
                        } else if (event.key === Qt.Key_Space || event.key === Qt.Key_V) {
                            if (viewer.browseHasImages) viewer.viewBrowseFolder()
                            event.accepted = true
                        }
                    }
                    delegate: Item {
                        required property var modelData
                        required property int index
                        width: browser.cellWidth; height: browser.cellHeight
                        Rectangle {
                            anchors.fill: parent; anchors.margins: 5; radius: 9
                            color: browseMouse.containsMouse ? theme.hover : "transparent"
                            Column {
                                anchors.fill: parent; anchors.margins: 7; spacing: 7
                                Rectangle {
                                    width: parent.width; height: 94; radius: 7
                                    color: modelData.isDir ? theme.surface : theme.mantle
                                    FolderIcon { anchors.centerIn: parent; visible: modelData.isDir; color: theme.accent }
                                    Image {
                                        anchors.fill: parent; anchors.margins: 3
                                        visible: !modelData.isDir; source: modelData.url
                                        asynchronous: true; fillMode: Image.PreserveAspectCrop
                                        sourceSize.width: 280; sourceSize.height: 190
                                    }
                                }
                                Label { width: parent.width; text: modelData.name; color: theme.text; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideMiddle; font.pixelSize: 12 }
                            }
                            MouseArea {
                                id: browseMouse; anchors.fill: parent; hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: { browser.currentIndex = index; browser.forceActiveFocus() }
                                onDoubleClicked: browser.openEntry(modelData)
                            }
                        }
                    }
                    Text {
                        anchors.centerIn: parent; visible: browser.count === 0
                        text: viewer.browseLoading ? "Scanning folder…" : (browseFilter.text.trim() ? "No matching files or folders" : "No folders or images here")
                        color: theme.muted; font.pixelSize: 18
                    }
                }
                Flickable {
                    id: flick; anchors.fill: parent; clip: true; visible: viewer.hasImage && !viewer.browseMode
                    contentWidth: Math.max(width, imageItem.orientedWidth); contentHeight: Math.max(height, imageItem.orientedHeight)
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.horizontal: ScrollBar {}
                    ScrollBar.vertical: ScrollBar {}
                    WheelHandler {
                        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                        acceptedModifiers: Qt.ControlModifier
                        onWheel: event => {
                            var delta = event.pixelDelta.y !== 0 ? event.pixelDelta.y : event.angleDelta.y
                            if (delta !== 0) {
                                // Smooth pixel deltas need proportional scaling; a mouse
                                // wheel step remains close to the existing 12% increment.
                                root.zoomBy(Math.pow(1.001, delta))
                                event.accepted = true
                            } else {
                                event.accepted = false
                            }
                        }
                    }
                    HoverHandler {
                        enabled: viewer.hasImage && !root.cropMode
                        cursorShape: flick.dragging ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    }
                    Image {
                        id: imageItem
                        source: viewer.currentUrl
                        visible: status !== Image.Error && !gifImage.visible && (root.activeColorPreview < 0 || !root.colorAdjusting)
                        asynchronous: true; cache: !viewer.dirty; autoTransform: true
                        retainWhileLoading: true
                        property size displayedSize: Qt.size(0, 0)
                        onStatusChanged: {
                            if (status === Image.Ready) {
                                displayedSize = sourceSize
                                neighborDelay.restart()
                            } else if (status === Image.Null)
                                displayedSize = Qt.size(0, 0)
                            if (status === Image.Ready || status === Image.Error)
                                root.filmstripReady = true
                        }
                        fillMode: Image.PreserveAspectFit
                        readonly property bool quarterTurn: viewer.rotation % 180 !== 0
                        readonly property real orientedWidth: quarterTurn ? height : width
                        readonly property real orientedHeight: quarterTurn ? width : height
                        readonly property real fitScale: Math.min(flick.width / Math.max(1, quarterTurn ? displayedSize.height : displayedSize.width),
                                                                  flick.height / Math.max(1, quarterTurn ? displayedSize.width : displayedSize.height))
                        width: displayedSize.width * (root.fitMode ? fitScale : root.zoom)
                        height: displayedSize.height * (root.fitMode ? fitScale : root.zoom)
                        x: (flick.contentWidth - width) / 2
                        y: (flick.contentHeight - height) / 2
                        rotation: viewer.rotation
                        transform: Scale { origin.x: imageItem.width / 2; origin.y: imageItem.height / 2; xScale: viewer.mirrored ? -1 : 1 }
                        Behavior on width { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                        Behavior on height { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                    }
                    Image {
                        id: neighborImage
                        visible: false
                        asynchronous: true
                        cache: true
                        autoTransform: true
                    }
                    AnimatedImage {
                        id: gifImage
                        source: root.gifSelected && !viewer.dirty
                                && imageItem.status === Image.Ready ? viewer.currentUrl : ""
                        visible: status === Image.Ready && !root.cropMode && !root.colorAdjusting
                        paused: root.gifPaused || viewer.browseMode || !visible
                        onSourceChanged: playing = true
                        cache: false
                        x: imageItem.x; y: imageItem.y
                        width: imageItem.width; height: imageItem.height
                        fillMode: Image.PreserveAspectFit
                        rotation: imageItem.rotation
                        transform: Scale {
                            origin.x: gifImage.width / 2
                            origin.y: gifImage.height / 2
                            xScale: viewer.mirrored ? -1 : 1
                        }
                    }
                    Repeater {
                        id: colorPreviews
                        model: 2
                        Image {
                            id: preview
                            required property int index
                            x: imageItem.x; y: imageItem.y
                            width: imageItem.width; height: imageItem.height
                            visible: root.colorAdjusting && root.activeColorPreview === index
                            // The provider exposes the latest frame on the GUI thread.
                            asynchronous: false
                            cache: false
                            rotation: imageItem.rotation
                            onStatusChanged: {
                                if (status === Image.Ready && root.colorAdjusting)
                                    root.activeColorPreview = index
                            }
                            transform: Scale {
                                origin.x: preview.width / 2
                                origin.y: preview.height / 2
                                xScale: viewer.mirrored ? -1 : 1
                            }
                        }
                    }
                    Item {
                        id: cropLayer
                        x: (flick.contentWidth - width) / 2
                        y: (flick.contentHeight - height) / 2
                        width: imageItem.orientedWidth
                        height: imageItem.orientedHeight
                        readonly property int pixelWidth: imageItem.quarterTurn ? imageItem.sourceSize.height : imageItem.sourceSize.width
                        readonly property int pixelHeight: imageItem.quarterTurn ? imageItem.sourceSize.width : imageItem.sourceSize.height
                        visible: root.cropMode && imageItem.status === Image.Ready
                        z: 20
                        property bool interacting: false
                        property bool syncingFields: false
                        // Keep the selection relative to the oriented image, independent of zoom.
                        property rect selection: Qt.rect(0.1, 0.1, 0.8, 0.8)

                        function resetSelection() {
                            selection = Qt.rect(0.1, 0.1, 0.8, 0.8)
                            projectSelection()
                            syncFields()
                        }
                        function projectSelection() {
                            if (!visible || interacting || width <= 0 || height <= 0) return
                            cropRect.x = selection.x * width
                            cropRect.y = selection.y * height
                            cropRect.width = selection.width * width
                            cropRect.height = selection.height * height
                            root.cropAspect = cropRect.width / cropRect.height
                        }
                        function syncNormalizedResize() {
                            cropRect.x = Math.max(0, Math.min(cropRect.x, width - cropRect.width))
                            cropRect.y = Math.max(0, Math.min(cropRect.y, height - cropRect.height))
                            syncFields()
                        }
                        function syncFields() {
                            if (!visible || width <= 0 || height <= 0) return
                            selection = Qt.rect(cropRect.x / width, cropRect.y / height,
                                                cropRect.width / width, cropRect.height / height)
                            syncingFields = true
                            cropXField.value = Math.round(cropRect.x / width * pixelWidth)
                            cropYField.value = Math.round(cropRect.y / height * pixelHeight)
                            cropWField.value = Math.round(cropRect.width / width * pixelWidth)
                            cropHField.value = Math.round(cropRect.height / height * pixelHeight)
                            syncingFields = false
                        }
                        function applyField(field) {
                            if (syncingFields || width <= 0 || height <= 0) return
                            var px = cropXField.value / Math.max(1, pixelWidth) * width
                            var py = cropYField.value / Math.max(1, pixelHeight) * height
                            var pw = cropWField.value / Math.max(1, pixelWidth) * width
                            var ph = cropHField.value / Math.max(1, pixelHeight) * height
                            if (field === "w" && root.cropAspectLocked) ph = pw / root.cropAspect
                            if (field === "h" && root.cropAspectLocked) pw = ph * root.cropAspect
                            cropRect.width = Math.max(24, Math.min(pw, width - px))
                            cropRect.height = Math.max(24, Math.min(ph, height - py))
                            cropRect.x = Math.max(0, Math.min(px, width - cropRect.width))
                            cropRect.y = Math.max(0, Math.min(py, height - cropRect.height))
                            root.cropAspect = cropRect.width / Math.max(1, cropRect.height)
                            syncFields()
                        }
                        onWidthChanged: projectSelection()
                        onHeightChanged: projectSelection()
                        onVisibleChanged: {
                            if (visible) Qt.callLater(projectSelection)
                        }

                        Rectangle { x: 0; y: 0; width: parent.width; height: cropRect.y; color: "#99000000" }
                        Rectangle { x: 0; y: cropRect.y + cropRect.height; width: parent.width; height: parent.height - y; color: "#99000000" }
                        Rectangle { x: 0; y: cropRect.y; width: cropRect.x; height: cropRect.height; color: "#99000000" }
                        Rectangle { x: cropRect.x + cropRect.width; y: cropRect.y; width: parent.width - x; height: cropRect.height; color: "#99000000" }

                        Rectangle {
                            id: cropRect
                            color: "transparent"; border.width: 2; border.color: theme.accent
                            property real startX; property real startY; property real startW; property real startH
                            property real pointerX; property real pointerY

                            MouseArea {
                                anchors.fill: parent; anchors.margins: 9
                                cursorShape: Qt.SizeAllCursor
                                drag.target: cropRect
                                drag.minimumX: 0; drag.maximumX: cropLayer.width - cropRect.width
                                drag.minimumY: 0; drag.maximumY: cropLayer.height - cropRect.height
                                onPressed: cropLayer.interacting = true
                                onPositionChanged: if (drag.active) Qt.callLater(cropLayer.syncFields)
                                onCanceled: { cropLayer.interacting = false; cropLayer.syncNormalizedResize() }
                                onReleased: { cropLayer.interacting = false; cropLayer.syncNormalizedResize() }
                            }

                            function beginResize(mouse, handle) {
                                cropLayer.interacting = true
                                startX = x; startY = y; startW = width; startH = height
                                var point = handle.mapToItem(cropLayer, mouse.x, mouse.y)
                                pointerX = point.x; pointerY = point.y
                            }
                            function resizeFrom(edge, mouse, handle) {
                                var point = handle.mapToItem(cropLayer, mouse.x, mouse.y)
                                var dx = point.x - pointerX; var dy = point.y - pointerY
                                var newX = startX; var newY = startY; var newW = startW; var newH = startH
                                if (edge.indexOf("r") >= 0) newW = Math.min(cropLayer.width - startX, Math.max(24, startW + dx))
                                if (edge.indexOf("l") >= 0) { newW = Math.min(startX + startW, Math.max(24, startW - dx)); newX = startX + startW - newW }
                                if (root.cropAspectLocked) {
                                    var horizontalEdge = edge.indexOf("l") >= 0 || edge.indexOf("r") >= 0
                                    if (!horizontalEdge) {
                                        if (edge.indexOf("b") >= 0) newH = Math.min(cropLayer.height - startY, Math.max(24, startH + dy))
                                        if (edge.indexOf("t") >= 0) { newH = Math.min(startY + startH, Math.max(24, startH - dy)); newY = startY + startH - newH }
                                        newW = newH * root.cropAspect
                                        newX = startX + (startW - newW) / 2
                                    } else {
                                        newH = Math.max(24, newW / root.cropAspect)
                                    }
                                    if (newH > cropLayer.height) { newH = cropLayer.height; newW = newH * root.cropAspect }
                                    if (edge.indexOf("t") >= 0) newY = startY + startH - newH
                                    if (newY < 0) { newY = 0; newH = startY + startH; newW = newH * root.cropAspect; if (edge.indexOf("l") >= 0) newX = startX + startW - newW }
                                    if (newY + newH > cropLayer.height) { newH = cropLayer.height - newY; newW = newH * root.cropAspect }
                                    if (newX < 0) { newX = 0; newW = startX + startW; newH = newW / root.cropAspect }
                                    if (newX + newW > cropLayer.width) { newW = cropLayer.width - newX; newH = newW / root.cropAspect }
                                } else {
                                    if (edge.indexOf("b") >= 0) newH = Math.min(cropLayer.height - startY, Math.max(24, startH + dy))
                                    if (edge.indexOf("t") >= 0) { newH = Math.min(startY + startH, Math.max(24, startH - dy)); newY = startY + startH - newH }
                                }
                                x = Math.max(0, newX); y = Math.max(0, newY); width = Math.min(newW, cropLayer.width - x); height = Math.min(newH, cropLayer.height - y)
                                cropLayer.syncFields()
                            }
                            function endResize() { cropLayer.interacting = false; root.cropAspect = width / Math.max(1, height) }

                            Repeater {
                                model: [
                                    { edge: "tl", ax: 0, ay: 0, cursor: Qt.SizeFDiagCursor },
                                    { edge: "t", ax: 0.5, ay: 0, cursor: Qt.SizeVerCursor },
                                    { edge: "tr", ax: 1, ay: 0, cursor: Qt.SizeBDiagCursor },
                                    { edge: "r", ax: 1, ay: 0.5, cursor: Qt.SizeHorCursor },
                                    { edge: "br", ax: 1, ay: 1, cursor: Qt.SizeFDiagCursor },
                                    { edge: "b", ax: 0.5, ay: 1, cursor: Qt.SizeVerCursor },
                                    { edge: "bl", ax: 0, ay: 1, cursor: Qt.SizeBDiagCursor },
                                    { edge: "l", ax: 0, ay: 0.5, cursor: Qt.SizeHorCursor }
                                ]
                                delegate: Rectangle {
                                    required property var modelData
                                    width: 14; height: 14; radius: 7
                                    x: modelData.ax * cropRect.width - width / 2
                                    y: modelData.ay * cropRect.height - height / 2
                                    color: theme.accent; border.width: 2; border.color: theme.text
                                    MouseArea {
                                        anchors.fill: parent; anchors.margins: -7
                                        cursorShape: modelData.cursor
                                        onPressed: mouse => cropRect.beginResize(mouse, parent)
                                        onPositionChanged: mouse => { if (pressed) cropRect.resizeFrom(modelData.edge, mouse, parent) }
                                        onReleased: cropRect.endResize()
                                        onCanceled: cropRect.endResize()
                                    }
                                }
                            }
                        }
                    }
                }
                Timer {
                    id: loadIndicatorDelay
                    interval: 180
                    running: flick.visible && imageItem.status === Image.Loading
                    onTriggered: loadNotice.delayed = true
                    onRunningChanged: if (running) loadNotice.delayed = false
                }
                Rectangle {
                    id: loadNotice
                    property bool delayed: false
                    readonly property bool failed: imageItem.status === Image.Error
                    visible: flick.visible && (failed || (delayed && imageItem.status === Image.Loading))
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 12
                    width: Math.min(parent.width - 24, loadLabel.implicitWidth + 24)
                    height: loadLabel.implicitHeight + 16
                    radius: 8
                    color: theme.mantle
                    border.color: failed ? theme.danger : theme.elevated
                    Label {
                        id: loadLabel
                        anchors.fill: parent; anchors.margins: 8
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideMiddle
                        color: theme.text
                        text: (loadNotice.failed ? "Could not open " : "Loading ") + viewer.displayName
                    }
                }
            }

            Rectangle {
                visible: root.sidePanel !== "" && !viewer.browseMode; Layout.preferredWidth: visible ? 310 : 0; Layout.fillHeight: true
                color: root.translucent(theme.mantle)
                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 18; spacing: 12
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: root.sidePanel === "info" ? "Information" : "Tools"; color: theme.text; font.pixelSize: 18; font.bold: true }
                        Item { Layout.fillWidth: true }
                        HyprToolButton { iconName: "window-close"; tip: "Close panel"; implicitWidth: 30; implicitHeight: 30; onClicked: root.sidePanel = "" }
                    }
                    ListView {
                        id: infoList
                        visible: root.sidePanel === "info"
                        onVisibleChanged: if (visible) viewer.requestMetadata()
                        Layout.fillWidth: true; Layout.fillHeight: true; clip: true; model: visible ? viewer.metadata : []
                        delegate: Column { required property var modelData; width: ListView.view.width; spacing: 3
                            Label { text: modelData.label; color: theme.muted; font.pixelSize: 11 }
                            Label { text: modelData.value; color: theme.text; width: parent.width; wrapMode: Text.WrapAnywhere }
                            Item { width: 1; height: 10 }
                        }
                    }
                    Flickable {
                        visible: root.sidePanel === "tools"
                        Layout.fillWidth: true; Layout.fillHeight: true
                        contentHeight: toolColumn.implicitHeight; clip: true
                        ScrollBar.vertical: ScrollBar {}
                        ColumnLayout {
                            id: toolColumn; width: parent.width; spacing: 8
                            Label { text: "Transform"; color: theme.muted; font.bold: true }
                            PanelButton { Layout.fillWidth: true; iconName: "object-rotate-left"; text: "Rotate left"; enabled: viewer.hasImage; onClicked: viewer.rotateLeft() }
                            PanelButton { Layout.fillWidth: true; iconName: "object-rotate-right"; text: "Rotate right"; enabled: viewer.hasImage; onClicked: viewer.rotateRight() }
                            PanelButton { Layout.fillWidth: true; iconName: "object-flip-horizontal"; text: "Mirror horizontally"; enabled: viewer.hasImage; onClicked: viewer.mirror() }
                            Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                            Label { text: "Edit"; color: theme.muted; font.bold: true }
                            PanelButton { Layout.fillWidth: true; iconName: "transform-crop"; text: "Crop…"; enabled: viewer.hasImage; onClicked: root.startCrop() }
                            PanelButton { Layout.fillWidth: true; iconName: "image-resize"; text: "Resize…"; enabled: viewer.hasImage; onClicked: resizeDialog.open() }
                            PanelButton { Layout.fillWidth: true; iconName: "image-adjust-colours"; text: "Adjust color"; enabled: viewer.hasImage; onClicked: root.colorAdjusting = !root.colorAdjusting }
                            ColumnLayout {
                                visible: root.colorAdjusting
                                Layout.fillWidth: true
                                spacing: 6
                                Label { text: "Brightness  " + brightnessSlider.value; color: theme.text }
                                ThemeSlider {
                                    id: brightnessSlider
                                    from: -100; to: 100; stepSize: 1
                                    Layout.fillWidth: true; trackColor: theme.elevated; accentColor: theme.accent
                                    onValueChanged: if (root.colorAdjusting && !colorPreviewTimer.running) colorPreviewTimer.start()
                                }
                                Label { text: "Contrast  " + contrastSlider.value; color: theme.text }
                                ThemeSlider {
                                    id: contrastSlider
                                    from: -100; to: 100; stepSize: 1
                                    Layout.fillWidth: true; trackColor: theme.elevated; accentColor: theme.accent
                                    onValueChanged: if (root.colorAdjusting && !colorPreviewTimer.running) colorPreviewTimer.start()
                                }
                                Label { text: "Saturation  " + saturationSlider.value; color: theme.text }
                                ThemeSlider {
                                    id: saturationSlider
                                    from: -100; to: 100; stepSize: 1
                                    Layout.fillWidth: true; trackColor: theme.elevated; accentColor: theme.accent
                                    onValueChanged: if (root.colorAdjusting && !colorPreviewTimer.running) colorPreviewTimer.start()
                                }
                                RowLayout {
                                    ModeTab { text: "Cancel"; onClicked: root.colorAdjusting = false }
                                    ModeTab {
                                        text: "Apply"; selected: true
                                        enabled: brightnessSlider.value !== 0 || contrastSlider.value !== 0 || saturationSlider.value !== 0
                                        onClicked: viewer.adjust(brightnessSlider.value, contrastSlider.value, saturationSlider.value)
                                    }
                                }
                            }
                            Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                            Label { text: "History"; color: theme.muted; font.bold: true }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 8
                                PanelButton { Layout.fillWidth: true; iconName: "edit-undo"; text: "Undo"; enabled: viewer.canUndo; onClicked: viewer.undo() }
                                PanelButton { Layout.fillWidth: true; iconName: "edit-redo"; text: "Redo"; enabled: viewer.canRedo; onClicked: viewer.redo() }
                            }
                            Item { Layout.fillWidth: true; Layout.preferredHeight: 8 }
                            Label { text: "File"; color: theme.muted; font.bold: true }
                            PanelButton { Layout.fillWidth: true; iconName: "document-save"; text: "Save changes"; enabled: root.hasUnsavedEdits; onClicked: overwriteDialog.open() }
                            PanelButton { Layout.fillWidth: true; iconName: "document-save-as"; text: "Save a copy…"; enabled: viewer.hasImage; onClicked: saveDialog.open() }
                            PanelButton { Layout.fillWidth: true; iconName: "edit-clear"; text: "Discard edits"; enabled: root.hasUnsavedEdits; onClicked: discardDialog.open() }
                        }
                    }
                }
            }
        }

        Rectangle {
            visible: root.cropMode
            Layout.fillWidth: true; Layout.preferredHeight: visible ? 46 : 0
            color: root.translucent(theme.mantle); border.color: theme.surface
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 5
                FixedIcon { name: "transform-crop"; size: 18; color: theme.accent }
                Label { text: "Crop"; color: theme.text; font.bold: true }
                Label { text: "X"; color: theme.muted; font.pixelSize: 11 }
                CropSpinBox { id: cropXField; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent; onValueModified: cropLayer.applyField("x") }
                Label { text: "Y"; color: theme.muted; font.pixelSize: 11 }
                CropSpinBox { id: cropYField; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent; onValueModified: cropLayer.applyField("y") }
                Label { text: "W"; color: theme.muted; font.pixelSize: 11 }
                CropSpinBox { id: cropWField; from: 1; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent; onValueModified: cropLayer.applyField("w") }
                Label { text: "H"; color: theme.muted; font.pixelSize: 11 }
                CropSpinBox { id: cropHField; from: 1; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent; onValueModified: cropLayer.applyField("h") }
                Item { Layout.fillWidth: true; Layout.minimumWidth: 4 }
                ModeTab { text: "Lock"; implicitWidth: 52; selected: root.cropAspectLocked; onClicked: { root.cropAspectLocked = !root.cropAspectLocked; root.cropAspect = cropRect.width / Math.max(1, cropRect.height) } }
                ModeTab { text: "Reset"; implicitWidth: 52; onClicked: cropLayer.resetSelection() }
                ModeTab { text: "Cancel"; implicitWidth: 56; onClicked: root.cropMode = false }
                ModeTab { text: "Apply"; implicitWidth: 54; selected: true; onClicked: root.applyCrop() }
            }
        }

        Rectangle {
            visible: viewer.thumbnailsVisible && viewer.files.length > 1 && !viewer.browseMode
            Layout.fillWidth: true; Layout.preferredHeight: visible ? 104 : 0; color: root.translucent(theme.mantle)
            ListView {
                anchors.fill: parent; anchors.margins: 8; orientation: ListView.Horizontal
                spacing: 8; clip: true
                model: viewer.thumbnailsVisible && root.filmstripReady ? viewer.files : []
                currentIndex: viewer.currentIndex
                onCurrentIndexChanged: positionViewAtIndex(currentIndex, ListView.Contain)
                delegate: Rectangle {
                    required property int index; width: 88; height: 88; radius: 8
                    color: index === viewer.currentIndex ? theme.accent : theme.elevated
                    Image { anchors.fill: parent; anchors.margins: 3; source: viewer.thumbnailUrl(index); asynchronous: true; fillMode: Image.PreserveAspectCrop; sourceSize.width: 180; sourceSize.height: 180 }
                    MouseArea {
                        anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            const target = index
                            if (target !== viewer.currentIndex)
                                root.protectEdits(() => viewer.setCurrentIndex(target))
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true; Layout.preferredHeight: 46; color: root.translucent(theme.surface)
            RowLayout { anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 12
                HyprToolButton {
                    iconName: "view-preview"; tip: viewer.thumbnailsVisible ? "Hide thumbnails" : "Show thumbnails"
                    checkable: true; checked: viewer.thumbnailsVisible
                    visible: !viewer.browseMode; enabled: viewer.files.length > 1
                    implicitWidth: 32; implicitHeight: 32
                    onClicked: viewer.thumbnailsVisible = !viewer.thumbnailsVisible
                }
                Label { text: viewer.browseMode ? viewer.browseEntries.length + " items" : viewer.statusText; color: theme.muted; font.pixelSize: 12 }
                Item { Layout.fillWidth: true }
                Label { visible: !viewer.browseMode; text: root.fitMode ? "Fit" : Math.round(root.zoom * 100) + "%"; color: theme.muted; font.pixelSize: 12 }
                HyprToolButton { visible: !viewer.browseMode; iconName: "zoom-out"; tip: "Zoom out"; enabled: viewer.hasImage; implicitWidth: 32; implicitHeight: 32; onClicked: root.zoomBy(1 / 1.2) }
                HyprToolButton { visible: !viewer.browseMode; iconName: "zoom-in"; tip: "Zoom in"; enabled: viewer.hasImage; implicitWidth: 32; implicitHeight: 32; onClicked: root.zoomBy(1.2) }
                HyprToolButton { visible: !viewer.browseMode; iconName: "zoom-fit-best"; tip: "Fit image"; enabled: viewer.hasImage; implicitWidth: 32; implicitHeight: 32; onClicked: root.resetView() }
                HyprToolButton { visible: !viewer.browseMode; glyph: "100%"; glyphFontSize: 11; tip: "Actual size"; enabled: viewer.hasImage; implicitWidth: 52; implicitHeight: 32; onClicked: root.actualSize() }
            }
        }
    }

    FileDialog {
        id: openDialog; title: "Open image"; fileMode: FileDialog.OpenFiles
        nameFilters: ["Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp *.tif *.tiff *.svg *.heic *.avif *.jxl)", "All files (*)"]
        onAccepted: {
            const urls = Array.from(selectedFiles)
            root.protectEdits(() => urls.length === 1 ? viewer.open(urls[0]) : viewer.openMany(urls))
        }
    }
    Dialog {
        id: unsavedDialog
        modal: true; anchors.centerIn: parent; padding: 18
        onClosed: root.pendingNavigation = null
        background: Rectangle { color: theme.mantle; radius: 10; border.color: theme.elevated }
        contentItem: ColumnLayout {
            spacing: 16
            Label { text: "Save changes before leaving?"; color: theme.text; font.bold: true }
            Label { text: "Save replaces the original file."; color: theme.muted }
            RowLayout {
                ModeTab { text: "Cancel"; onClicked: unsavedDialog.close() }
                ModeTab { text: "Discard"; onClicked: { viewer.discardEdits(); root.continueNavigation() } }
                ModeTab { text: "Save"; selected: true; onClicked: viewer.saveOverwrite() }
            }
        }
    }
    Popup {
        id: savingPopup
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true; focus: true; padding: 18
        closePolicy: Popup.NoAutoClose
        background: Rectangle { color: theme.mantle; radius: 10; border.color: theme.elevated }
        contentItem: RowLayout {
            spacing: 12
            BusyIndicator { running: savingPopup.visible; Layout.preferredWidth: 32; Layout.preferredHeight: 32 }
            Label { text: "Saving image…"; color: theme.text }
        }
    }
    FileDialog { id: saveDialog; title: "Save transformed copy"; fileMode: FileDialog.SaveFile; currentFile: viewer.hasImage ? "file:///" + viewer.currentPath.replace(/\.[^.]+$/, "-edited.png") : ""; nameFilters: ["PNG image (*.png)", "JPEG image (*.jpg)", "WebP image (*.webp)"]; onAccepted: viewer.saveAs(selectedFile) }
    MessageDialog { id: trashDialog; title: "Move to Trash?"; text: root.hasUnsavedEdits ? viewer.displayName + "\nUnsaved edits will be discarded." : viewer.displayName; buttons: MessageDialog.Ok | MessageDialog.Cancel; onAccepted: viewer.moveToTrash() }
    MessageDialog { id: overwriteDialog; title: "Save changes?"; text: "Replace " + viewer.displayName + "? Supported metadata is copied when ExifTool is available."; buttons: MessageDialog.Ok | MessageDialog.Cancel; onAccepted: viewer.saveOverwrite() }
    Dialog {
        id: discardDialog; title: ""; modal: true; anchors.centerIn: parent; padding: 18
        background: Rectangle { color: theme.mantle; radius: 10; border.color: theme.elevated }
        contentItem: ColumnLayout {
            spacing: 16
            Label { text: "Discard edits?"; color: theme.text; font.pixelSize: 17; font.bold: true }
            Label { text: "Return to the original image?"; color: theme.muted }
            RowLayout {
                Layout.alignment: Qt.AlignRight; spacing: 8
                ModeTab { text: "Cancel"; onClicked: discardDialog.close() }
                ModeTab { text: "Discard"; selected: true; onClicked: { viewer.discardEdits(); discardDialog.close() } }
            }
        }
    }
    MessageDialog { id: errorDialog; title: "HyprMV"; buttons: MessageDialog.Ok }

    Dialog {
        id: appearanceDialog
        title: ""
        modal: true; anchors.centerIn: parent
        padding: 20
        background: Rectangle { color: theme.mantle; radius: 12; border.color: theme.elevated }
        contentItem: ColumnLayout {
            spacing: 16
            RowLayout {
                Layout.fillWidth: true
                Label { text: "Appearance"; color: theme.text; font.pixelSize: 18; font.bold: true }
                Item { Layout.fillWidth: true }
                HyprToolButton { iconName: "window-close"; tip: "Close"; implicitWidth: 30; implicitHeight: 30; onClicked: appearanceDialog.close() }
            }
            GridLayout {
                columns: 2; rowSpacing: 14; columnSpacing: 20
                Label { text: "Color theme"; color: theme.text }
                ThemeComboBox {
                    id: themePicker; Layout.preferredWidth: 240
                    baseColor: theme.base; surfaceColor: theme.surface; hoverColor: theme.elevated; textColor: theme.text; accentColor: theme.accent
                    model: ["Monokai Pro", "Catppuccin Mocha", "Nord", "Dracula", "Gruvbox Dark"]
                    Component.onCompleted: currentIndex = Math.max(0, find(viewer.themeName))
                    onActivated: viewer.themeName = currentText
                }
                Label { text: "Transparency"; color: theme.text }
                RowLayout {
                    ThemeSlider {
                        from: 0.55; to: 1.0; stepSize: 0.01
                        trackColor: theme.elevated; accentColor: theme.accent
                        value: viewer.windowOpacity; Layout.preferredWidth: 185
                        onMoved: viewer.windowOpacity = value
                    }
                    Label { text: Math.round(viewer.windowOpacity * 100) + "%"; color: theme.muted; Layout.preferredWidth: 42 }
                }
                Label { text: "Icon pack"; color: theme.text }
                ThemeComboBox {
                    id: iconPicker; Layout.preferredWidth: 240
                    baseColor: theme.base; surfaceColor: theme.surface; hoverColor: theme.elevated; textColor: theme.text; accentColor: theme.accent
                    model: viewer.iconThemes
                    Component.onCompleted: currentIndex = Math.max(0, find(viewer.iconTheme))
                    onActivated: viewer.iconTheme = currentText
                }
            }
            Label {
                text: "Uses installed freedesktop icon themes. Changes are saved automatically."
                color: theme.muted; font.pixelSize: 11; wrapMode: Text.Wrap; Layout.preferredWidth: 390
            }
        }
    }

    Dialog {
        id: resizeDialog; title: ""; modal: true; anchors.centerIn: parent; padding: 18
        onOpened: { resizeW.value = viewer.imageWidth; resizeH.value = viewer.imageHeight }
        background: Rectangle { color: theme.mantle; radius: 10; border.color: theme.elevated }
        contentItem: ColumnLayout {
            spacing: 16
            Label { text: "Resize image"; color: theme.text; font.pixelSize: 17; font.bold: true }
            GridLayout {
                columns: 2; rowSpacing: 10; columnSpacing: 16
                Label { text: "Width"; color: theme.text }
                CropSpinBox { id: resizeW; from: 1; to: 50000; implicitWidth: 120; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent }
                Label { text: "Height"; color: theme.text }
                CropSpinBox { id: resizeH; from: 1; to: 50000; implicitWidth: 120; baseColor: theme.base; surfaceColor: theme.surface; textColor: theme.text; accentColor: theme.accent }
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight; spacing: 8
                ModeTab { text: "Cancel"; onClicked: resizeDialog.close() }
                ModeTab { text: "Resize"; selected: true; onClicked: { if (viewer.resizeImage(resizeW.value, resizeH.value)) resizeDialog.close() } }
            }
        }
    }

}

