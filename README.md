# HyprMV

A fast Qt 6 image viewer designed to visually belong beside HyprFM on Hyprland.

## Build

Requires Qt 6.8 or newer. Run the backend regression checks with
`ctest --test-dir build --output-on-failure` after building.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/hyprmv ~/Pictures/example.jpg
```

## Current feature set

- Open one or many images, folders, command-line paths, and dropped files
- Navigate all supported sibling images with a thumbnail filmstrip
- Fit, zoom, pan, actual size, transform preview, and fullscreen
- Animated GIF playback with pause and restart. Pixel edits use the first frame
  and can be exported as a still-image copy.
- Rotate and mirror non-destructively; save a transformed copy
- Copy decoded image data, view metadata, move to Trash, reveal in HyprFM
- Non-destructive crop, resize, brightness/contrast/saturation, undo, and redo
- Save, discard, or cancel before leaving an edited image
- Atomic overwrite with checked metadata copying when ExifTool is installed
- Background EXIF/IPTC/XMP inspection when ExifTool is installed
- Switchable Gwenview-style Information and Tools side panels
- Folder-wide navigation when a single image is opened
- Bottom-right zoom-out, fit, and zoom-in controls
- Built-in folders-first browse mode on an argument-free launch, starting in
  Pictures with thumbnail-grid, parent-folder, and Pictures-home navigation
- Wayland-native frameless window with selectable themes and a Monokai Pro default

Planned Gwenview-parity modules include print, wallpaper actions, metadata
editing, animation controls, RAW workflows, and configurable themes/shortcuts.
