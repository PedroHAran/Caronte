import QtQuick

// Tokens de diseno para Modo Claro y Modo Oscuro (RUI-02, RUI-04).
QtObject {
    property bool dark: false

    readonly property color windowBg:        dark ? "#0F172A" : "#F8FAFC"
    readonly property color sidebarBg:       dark ? "#111C33" : "#FFFFFF"
    readonly property color surfaceBg:       dark ? "#1E293B" : "#FFFFFF"
    readonly property color surfaceHover:    dark ? "#273549" : "#F1F5F9"
    readonly property color inputBg:         dark ? "#0F172A" : "#FFFFFF"
    readonly property color border:          dark ? "#334155" : "#E2E8F0"
    readonly property color borderStrong:    dark ? "#475569" : "#CBD5E1"

    readonly property color textPrimary:     dark ? "#F8FAFC" : "#0F172A"
    readonly property color textSecondary:   dark ? "#94A3B8" : "#475569"
    readonly property color textMuted:       dark ? "#64748B" : "#64748B"

    readonly property color accent:          dark ? "#3B82F6" : "#2563EB"
    readonly property color accentHover:     dark ? "#60A5FA" : "#1D4ED8"
    readonly property color accentText:      "#FFFFFF"
    readonly property color accentSoftBg:    dark ? "#1E3A5F" : "#EFF6FF"

    readonly property color positive:        dark ? "#34D399" : "#059669"
    readonly property color danger:          dark ? "#F87171" : "#DC2626"
    readonly property color dangerSoftBg:    dark ? "#451A1A" : "#FEF2F2"
    readonly property color badgeBg:         dark ? "#334155" : "#E2E8F0"

    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 14
}
