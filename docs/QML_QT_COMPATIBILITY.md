# Qt / QML compatibility

## Supported desktop baseline

The macOS desktop build uses Qt 6.7.3. Keep the desktop QML source compatible with this baseline; macOS 11 remains the minimum deployment target. Other platforms currently use Qt 6.12.1, so do not assume that an API available there is also available in the macOS Qt 6.7.3 build.

## Import versioning

Prefer versionless Qt 6 imports in QML files that need APIs introduced in Qt 6:

```qml
import QtQuick
import QtQuick.Controls
```

A versioned compatibility import such as `import QtQuick 2.15` limits the visible API to that import version. It can therefore hide Qt 6 properties even when the linked Qt runtime is newer.

### CP100FX startup failure

The reported failure chain was:

`ControlLayoutCP100FX → PresetViewFx → RF → BaseModule`.

The actionable diagnostic was `MouseArea.focusPolicy is not available in QtQuick 2.15` in `ModulesFX/BaseModule.qml`. `Item.focusPolicy` was introduced in Qt 6.7 and is inherited by `MouseArea`; the property is valid with the Qt 6.7 API, but not exposed by the file's `QtQuick 2.15` import.

The fix is to use versionless `import QtQuick` in `PangaeaFrontend/Desktop/qml/ModulesFX/BaseModule.qml` and retain `focusPolicy: Qt.StrongFocus`. Do not remove the property as a workaround: it controls keyboard focus behavior.

Other source occurrences were classified during the audit:

- `MouseArea.focusPolicy` in `PresetViewFx.qml`, `MButton.qml`, `EqPoint.qml`, and `ParameterDial.qml` use versionless QtQuick imports.
- `Dial.focusPolicy` in `ParameterDial.qml` is a Qt Quick Controls property.
- `MComboHorizontal.qml` exposes the ComboBox focus policy through an alias; `FileBrowserWindow.qml` uses that alias.

## Static compatibility review

The initial source-level search checked the desktop QML sources for the reported focus-policy usage and selected API names known to have been introduced after Qt 6.7. No matches were found for:

- `delegateModelAccess`
- `safeAreaMargins`
- `popupType`
- `mutabilityGroup`
- `font.variableAxes`
- `Accessible.announce`
- `accessibleIdentifier`
- `focusReason`

The existing `pragma ComponentBehavior: Bound` use is compatible with Qt 6.7 (introduced in Qt 6.4).

This is a targeted source search, not proof that every QML property and method has been validated against the Qt 6.7.3 type metadata. Static searches can miss dynamically constructed property names, inherited-type mismatches, and runtime-only loading paths.

## Required validation

On the designated Qt 6.7.3 macOS environment:

1. Run `qmllint` against the complete Desktop QML source set using the actual project import paths and generated QML modules.
2. Build the Debug desktop application.
3. Launch a CP100FX Mock device and verify that the complete control layout loads, including RF and the other dynamically selected FX modules.
4. Exercise module selection, enable/disable, focus/navigation, and parameter controls.
5. Capture and resolve any remaining QML warnings, especially `Type ... unavailable` messages; treat them as potentially cascading until the first underlying diagnostic is identified.
6. Repeat the check from a clean checkout of the integrated `dev` after merge.

No Qt build, qmllint run, or runtime verification has been performed by the coding agent for this change. Record the owner's actual Qt 6.7.3 validation result in `HANDOFF.md` after it is completed.
