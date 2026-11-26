import QtQuick 2.15
import QtQuick.Window 2.15
import QtQml 2.15
import QtQml.Models 2.15
import Qt.labs.settings 1.1

QtObject {
    id: prefs

    // file: URL of the config file.
    required property string location

    readonly property var defaults: ({
        style: { look: "notch", accent: "#0a84ff", coverTint: true, musicEdge: true, musicEdgeColor: "", liveBars: true, theme: "dark", translucent: false, color: "", opacity: -1 },
        shape: { height: 32, idleWidth: 180, compactWidth: 260, radius: 12, ears: 8 },
        behaviour: { cycleSeconds: 6, swipeHoldSeconds: 15, pausedMinutes: 5, openOnHover: false, coverLookup: true, lyrics: true, pillLyrics: true, titleScroll: true, titleScrollSpeed: 30, titleScrollPause: 1.5, lyricSourcesOff: [] },
        weather: { city: "", latitude: 0, longitude: 0, fahrenheit: false },
        quickButtons: { hidden: [] },
        panel: { time: true, date: true },
        show: { levels: true, notifications: true, privacy: true, devices: true, meetings: true, power: true, jobs: true },
        idle: { mode: "glances", events: true, battery: true, time: true, weather: true, updates: false, todo: true, animateOnHoverOnly: true },
        history: { save: true, days: 7, system: true, apps: true, others: true, off: [] },
        fullScreen: { levels: true, jobs: true, privacy: true, devices: true, power: true, allNotifications: false, urgent: [] }
    })

    // look: "notch" (joined to the top edge) or "pill" (floating below it).
    property Settings style: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "style"
        property string look: "notch"
        property string accent: "#0a84ff"
        // Music controls take the cover's main colour.
        property bool coverTint: true
        // A thin outline round the pill while music shows, in the cover's colour ("") or "#rrggbb".
        property bool musicEdge: true
        property string musicEdgeColor: ""
        // The pill's level bars follow the sound instead of a loop.
        property bool liveBars: true
        // "dark", "light" or "system" (follows Plasma's colour scheme).
        property string theme: "dark"
        // Blur what shows through when the island isn't fully opaque.
        property bool translucent: false
        // "" for the theme's colour, else "#rrggbb".
        property string color: ""
        // Percent, 20..100; -1 until first set (see L.islandOpacity).
        property int opacity: -1
    }

    property Settings shape: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "shape"
        property int height: 32
        property int idleWidth: 180
        property int compactWidth: 260
        property int radius: 12
        property int ears: 8
    }

    property Settings behaviour: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "behaviour"
        property int cycleSeconds: 6
        property int swipeHoldSeconds: 15
        property int pausedMinutes: 5
        property bool openOnHover: false
        property bool coverLookup: true
        property bool lyrics: true
        // The pill shows the line being sung instead of the title.
        property bool pillLyrics: true
        // A title too long for the pill scrolls; off, it's cut short with "…".
        property bool titleScroll: true
        // How fast a title too long for the pill scrolls, in pixels a second.
        property int titleScrollSpeed: 30
        // Seconds a scrolling title rests at its start before each pass.
        property real titleScrollPause: 1.5
        // Lyrics sources turned off in Settings, by name (L.lyricSources).
        property var lyricSourcesOff: []
        // The first-run tour has been seen or skipped.
        property bool tourSeen: false
    }

    // Calendar links are not part of reset: they are the user's data, not a look.
    property Settings calendar: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "calendar"
        property var icsUrls: []
        property var disabled: []
        property int refreshMinutes: 15
        // A country key from L.HOLIDAY_COUNTRIES, "" for none, or "auto" (from the system language).
        property string holidays: "auto"
        // Festivals and religious days, besides public holidays.
        property bool observances: true
    }

    // An empty city means: find the location from the internet connection.
    property Settings weather: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "weather"
        property string city: ""
        property real latitude: 0
        property real longitude: 0
        property bool fahrenheit: false
    }

    property Settings quickButtons: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "quickButtons"
        property var hidden: []
    }

    // The animation file is kept on reset, like calendar links: it's the user's own pick.
    property Settings idle: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "idle"
        property string mode: "glances"
        property bool events: true
        property bool battery: true
        property bool time: true
        property bool weather: true
        property bool updates: false
        property bool todo: true
        property bool animateOnHoverOnly: true
        property string animation: ""
    }

    property Settings show: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "show"
        property bool levels: true
        property bool notifications: true
        property bool privacy: true
        property bool devices: true
        property bool meetings: true
        property bool power: true
        property bool jobs: true
    }

    // Notification history. off holds the keys of apps switched off. known is JSON text of the apps
    // seen so far, [{ key, name, icon, kind }]; it and lastSeen are data, so reset leaves them alone.
    property Settings history: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "history"
        property bool save: true
        property int days: 7
        property bool system: true
        property bool apps: true
        property bool others: true
        property var off: []
        property string known: "[]"
        property real lastSeen: 0
    }

    // What comes in front of a full-screen app. urgent holds notification keys (L.notifKey).
    property Settings fullScreen: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "fullScreen"
        property bool levels: true
        property bool jobs: true
        property bool privacy: true
        property bool devices: true
        property bool power: true
        property bool allNotifications: false
        property var urgent: []
    }

    // The user's own data, so reset leaves it alone. Links are JSON: [{ name, url }].
    property Settings tools: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "tools"
        property string links: "[]"
        property var colors: []
    }

    property Settings panel: Settings {
        fileName: prefs.location.replace(/^file:\/\//, "")
        category: "panel"
        property string extraTool: "clipboard"
        // The clock and date at the top of the open panel.
        property bool time: true
        property bool date: true
    }

    function reset() {
        for (const group in defaults)
            for (const key in defaults[group])
                prefs[group][key] = defaults[group][key]
    }
}
