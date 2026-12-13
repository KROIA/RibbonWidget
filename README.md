# Qt-Ribbon-Widget
A Ribbon widget for Qt

## Requirements
C++23, CMake >= 3.20, Qt 5.15+ or Qt 6 (Widgets).

## Build
```
build.bat                 # configure + build x64-Debug and x64-Release
build.bat x64-Release     # build a single CMake preset
build.bat list            # list presets
```
Or use the CMake presets directly (`cmake --preset x64-Release`, `cmake --build --preset x64-Release`).
Available presets: `x64-Debug`, `x64-Release`, `x64-Debug-Profile`, `x64-Release-Profile`.

To use the library in another CMake project, include `RibbonWidget.cmake` (a `FetchContent` wrapper that
adds `RibbonWidget_shared` / `RibbonWidget_static` to your dependency lists). Set `RibbonWidget_NO_EXAMPLES`
and `RibbonWidget_NO_UNITTESTS` to skip examples and tests.

## Usage
Everything is available through one header and the `RibbonWidget` namespace:
```cpp
#include "RibbonWidget.h"
```

The `Ribbon` is a `QObject` child of the `QToolBar` you pass in, so it needs no manual delete.
Place a `QToolBar` in your `QMainWindow` (e.g. in Qt Designer) and construct the ribbon with it:

```cpp
Q_INIT_RESOURCE(RibbonIcons); // register the bundled ":/icons/..." resources (once, e.g. before creating the ribbon)

auto* ribbon = new RibbonWidget::Ribbon(ui.mainToolBar);
```

### Tabs, groups and buttons
Passing a parent adds the new object to it automatically: a `RibbonTab` with a `Ribbon*` parent is added to
that ribbon, a `RibbonButtonGroup` with a `RibbonTab*` parent to that tab, a button with a
`RibbonButtonGroup*` parent to that group. Calling `addTab()` / `addGroup()` / `addButton()` explicitly
for an already added object is a harmless no-op.

```cpp
using namespace RibbonWidget;

RibbonTab* tabEdit = new RibbonTab("Editing", ":/icons/create_new_2.png", ribbon);

RibbonButtonGroup* groupEdit = new RibbonButtonGroup("Edit", tabEdit);

// Plain button: text, tooltip, icon, enabled
auto* undo = new RibbonButton("Undo", "Undo last step", ":/icons/arrowCClockwise.png", true, groupEdit);
connect(undo, &QToolButton::clicked, this, &MainWindow::onUndo);
```

### Buttons bound to a QAction
A button created from a `QAction` follows the action's text, tooltip, icon, enabled, checkable and
checked state. Clicking the button triggers the action, and the tooltip shows the action's shortcut.

```cpp
QAction* saveAction = new QAction(QIcon(":/icons/floppy_disk.png"), "Save", this);
saveAction->setShortcut(QKeySequence::Save);
connect(saveAction, &QAction::triggered, this, &MainWindow::onSave);

new RibbonButton(saveAction, groupEdit);   // appears in the group, tooltip "Save (Ctrl+S)"
```

### Long labels on two lines
By default a label that does not fit is elided. With `setLabelWrap(true)` a button shows a long label on
two balanced lines, like Office. It breaks at a space, after a hyphen or at a soft hyphen (U+00AD), once
the label is wider than the text room of a 48 px button (48 px, or the icon if wider, minus twice the
style's frame width). A soft hyphen shows as `-` at the end of the first line and is invisible otherwise.
Only the drawn label is wrapped: `text()`, the action's text and the tooltip keep one line, and a new text
is wrapped again. A wrapping button reserves the height of two lines and is its widest line plus twice the
frame width plus 1 px wide (at least 48 px), plus the menu arrow when it has a menu.

```cpp
auto* simulate = new RibbonButton("Simulation starten", "Start", ":/icons/play.png", true, groupEdit);
simulate->setLabelWrap(true);   // "Simulation" / "starten"

auto* supply = new RibbonButton(QString("Strom%1versorgung").arg(QChar(0x00AD)), "", ":/icons/power.png", true, groupEdit);
supply->setLabelWrap(true);     // "Strom-" / "versorgung"
```

Ribbon buttons have a 48 × 48 minimum while they show text (`minimumSizeHint()`); in
`Qt::ToolButtonIconOnly` they can shrink to the icon.

### InformativeToolButton: progress and loading circle
`InformativeToolButton` is a `RibbonButton` that can draw a progress bar, a loading circle and a flashing
overlay on top of its icon. It also has an action constructor: `InformativeToolButton(QAction*, RibbonButtonGroup*)`.

```cpp
auto* open = new InformativeToolButton("Open", "Open", ":/icons/document.png", true, groupEdit);
open->setLoadingCircleColor(QColor(255, 0, 0));
open->enableLoadingCircle(true);       // spinning circle while busy

auto* export_ = new InformativeToolButton("Export", "Export", ":/icons/file_2.png", true, groupEdit);
export_->setProgressColor(QColor(0, 255, 255));
export_->setProgress(0.5f);            // update this while the work runs
```
Other helpers: `setLoadingCircleSpeed()`, `setLoadingCircleAngle()`, `setOverlayColor()`,
`setOverlayEnable()`, `overlayFlash()`.

### Switching tab sets
Tabs can be hidden and shown without losing their groups and buttons; a hidden tab reappears at its
original position. Use this to swap between e.g. an edit mode and a simulation mode:

```cpp
RibbonTab* tabEdit = new RibbonTab("Editing",    ":/icons/create_new_2.png",  ribbon);
RibbonTab* tabSim  = new RibbonTab("Simulation", ":/icons/developerTool.png", ribbon);

void MainWindow::setSimulationMode(bool sim)
{
    ribbon->setTabVisible(tabEdit, !sim);
    ribbon->setTabVisible(tabSim,  sim);
    ribbon->setCurrentTab(sim ? tabSim : tabEdit);
}

connect(ribbon, &Ribbon::currentTabChanged, this, [](RibbonTab* tab) { /* ... */ });
```

### Accent colours (contextual tabs)
A tab with an accent colour gets a coloured line on its outer edge, a tinted background while selected
(about 18 % of the colour over the window colour), a tinted hover (about 10 %) and its text in the
palette's `WindowText`. Tabs without an accent look as before. The colour stays with the tab when it is
hidden, shown, removed or added again, and the tints follow palette changes.

```cpp
tabCircuit->setAccentColor(QColor(0, 120, 215));
ribbon->setAccentLineWidth(3);        // default 3 px, 0 = no line
tabCircuit->setAccentColor(QColor()); // remove the accent
```

The ribbon follows the application palette (`QApplication::setPalette`) at runtime, e.g. a switch to dark
mode; a palette set on `getTabWidget()` itself is kept.

Other `Ribbon` functions: `isTabVisible(tab)`, `currentTab()`, `removeTab(tab)` (detaches the tab without
deleting it, so it can be added again with `addTab`), `getTabBar()` (e.g. `ribbon->getTabBar()->setFocus()`
to give the ribbon keyboard focus). A focused `RibbonButton` is activated with Space or Enter/Return.

A complete example is in `examples/RibbonWidgetSandbox`.

## License
This project is licensed under the GNU Lesser General Public License v3.0 - see the [LICENSE.md](LICENSE.md) file for details.

## Acknowledgments
- Icons from [icons8.com](https://icons8.com/)

## Changelog

| Version | Date | Summary |
|---|---|---|
| [1.4.0](changelogs/1.4.0.md) | 2026-12-13 | Two-line labels: frame-based break and width, soft hyphens, menu arrow room; no 48 × 48 minimum for icon-only buttons ([#8](https://github.com/KROIA/RibbonWidget/issues/8)) |
| [1.3.0](changelogs/1.3.0.md) | 2026-12-13 | removeGroup/removeButton work, by-name buttons no longer crash, vertical toolbar at start, `RibbonButton` gets `Q_OBJECT` (rebuild) |
| [1.2.0](changelogs/1.2.0.md) | 2026-12-13 | Accent colour per tab, two-line button labels, tab colours follow every palette switch |
| [1.1.0](changelogs/1.1.0.md) | 2026-12-01 | Tab colors follow the palette (dark mode), `Ribbon::getTabBar()`, Enter/Return activates buttons |
| [1.0.0](changelogs/1.0.0.md) | 2026-11-11 | Show/hide/select tabs from code, `QAction`-bound ribbon buttons, construction and teardown crash fixes |
