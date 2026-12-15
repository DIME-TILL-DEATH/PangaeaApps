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

### CP100FX Mock startup failure — resolved

The reported failure chain was:

`ControlLayoutCP100FX → PresetViewFx → RF → BaseModule`.

The actionable diagnostic was `MouseArea.focusPolicy is not available in QtQuick 2.15` in `ModulesFX/BaseModule.qml`. `Item.focusPolicy` was introduced in Qt 6.7 and is inherited by `MouseArea`; the property is valid with the Qt 6.7 API, but not exposed by the file's `QtQuick 2.15` import.

The fix is to use versionless `import QtQuick` in `PangaeaFrontend/Desktop/qml/ModulesFX/BaseModule.qml` and retain `focusPolicy: Qt.StrongFocus`. Do not remove the property as a workaround: it controls keyboard focus behavior.

Other source occurrences were classified during the audit:

- `MouseArea.focusPolicy` in `PresetViewFx.qml`, `MButton.qml`, `EqPoint.qml`, and `ParameterDial.qml` use versionless QtQuick imports.
- `Dial.focusPolicy` in `ParameterDial.qml` is a Qt Quick Controls property.
- `MComboHorizontal.qml` exposes the ComboBox focus policy through an alias; `FileBrowserWindow.qml` uses that alias.

**Owner runtime validation (2026-12-16):** the owner reports that all tested device interfaces and modules now work successfully: CP100FX, CP100FX-S, CP16 Legacy, CP16 Modern, and LA3. The original `MouseArea.focusPolicy` diagnostic and its cascading `PresetViewFx` / `RF` / `BaseModule` type-unavailable errors no longer appear in the supplied runtime log. This confirms the reported functional issue is resolved in the tested environment.

The supplied log still contains separate warnings/errors (including `ParameterDial.qml` reporting `ReferenceError: module is not defined`, recursive Qt Quick Layouts rearrange warnings, CP16 Legacy pen-width warnings, CP16 Modern font fallback warnings, and macOS text-services messages). These are not part of this compatibility fix and are deferred to a separate cleanup task after the currently agreed tasks are completed. Do not treat the `ParameterDial` runtime error as resolved by this change.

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

## Remaining validation

The owner has completed runtime functional checks for the five device families listed above on the designated Qt 6.7.3 environment. The coding agent did not run a Qt build or `qmllint`. After squash merge, repeat the relevant runtime check from a clean checkout of integrated `dev`; run `qmllint` against the complete Desktop QML source set using the actual project import paths and generated QML modules when the local environment is available.
