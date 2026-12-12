# RShift Auto Build Menu (Geode mod, GD 2.2074)

Right Shift opens a menu. In the level editor it opens Auto Build.

## Build locally
1. Install Geode CLI + SDK (docs.geode-sdk.org/getting-started/geode-cli) and Visual Studio Build Tools.
2. In this folder run: `geode build`
3. Put the resulting `.geode` file in `Geometry Dash/geode/mods/`.

## Build with GitHub (no installs)
1. Create a GitHub repo and upload everything in this folder (including `.github`).
2. Actions tab -> "Build Mod" -> wait for green check.
3. Download the "Build Output" artifact, unzip, and put the `.geode` file in `Geometry Dash/geode/mods/`.
