# Changelog

All notable changes to this project are documented here.

## [0.1.0] - 2026-12-07

First public release of the Plasma 5 X11 port.

- Ports Alnyz's Dynamic Island to Qt 5.15, KDE Frameworks 5 and X11.
- Keeps the island, panel, music, notifications, timer, weather, clipboard, notes and To-Do features from the upstream Plasma 6 app.
- Includes local fixes for session-manager registration, settings persistence, X11 input regions, window stacking, PowerDevil brightness and weather location lookup.
- Ships QML and C++ tests, with a GitHub Actions build and test workflow.

Based on [Alnyz/dynamic-island](https://github.com/Alnyz/dynamic-island) branch `port/plasma5-x11` at commit `cdc1fdefa7ae844ebf0fa9ba0f5b6e4c48d239da`.
