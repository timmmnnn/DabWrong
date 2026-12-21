# Contributing to DabWrong

Thanks for looking. DabWrong is a small hobby project, so every build report, bug and pull request helps. This page covers how to check a change on your own computer and what a pull request needs.

## Ways to help

- **Share your build.** Photos, your calibration numbers and what you'd change are the most useful thing right now, because nobody has printed and tuned many of these yet. Use the [share your build](https://github.com/timmmnnn/DabWrong/issues/new?template=share-your-build.yml) form.
- **Report a bug.** The [bug report](https://github.com/timmmnnn/DabWrong/issues/new?template=bug-report.yml) form asks for your board, firmware version, Home Assistant version and logs, which is usually enough to find the problem.
- **Suggest a feature.** Use the [feature request](https://github.com/timmmnnn/DabWrong/issues/new?template=feature-request.yml) form. Check the [roadmap](ROADMAP.md) first, it may already be planned.
- **Fix something.** Small fixes can go straight to a pull request. For anything bigger, open an issue first so we can agree on the approach.

## Check your change locally

Run the checks for the parts you touched. The same checks run on GitHub for every push and pull request.

### Firmware

You need Python 3.11 or newer and the ESPHome version the build check uses (see `ESPHOME_VERSION` in [.github/workflows/firmware.yml](.github/workflows/firmware.yml)):

```bash
pip install "esphome==2026.11.3"
cd firmware
cat > secrets.yaml <<'SECRETS'
wifi_ssid: "test-network"
wifi_password: "test-password"
dab_api_key: "Y2ktZHVtbXkta2V5LW5vdC1hLXJlYWwtc2VjcmV0ISE="
SECRETS
esphome config dabwrong.yaml
esphome compile dabwrong.yaml
```

Those are dummy secrets, the same kind the build check uses, so you can compile without your real Wi-Fi details. Use [secrets.example.yaml](firmware/secrets.example.yaml) when you build for a real device.

If you change anything shared, compile all six configs: `dabwrong.yaml`, `dabwrong-atoms3.yaml`, `dabwrong-stickc-plus.yaml` and their three `-web` versions. The `-web` builds go to the browser installer, so they must never contain a secret. `secrets.yaml` is ignored by git; keep it that way.

If your copy has a `tests/` folder, also run the logic tests. They need only a C++ compiler:

```bash
tests/run.sh
```

### Housing

The print files are made from [hardware/housing/dabwrong_shell.scad](hardware/housing/dabwrong_shell.scad). If you change the model, regenerate the STLs and commit them with it, or the housing check fails:

```bash
pip install "trimesh>=4" numpy scipy    # plus OpenSCAD 2021.01 or newer
tools/housing/export.sh
```

That renders the shell, lid and hood, checks each one is closed and flat on the bed, and checks that nothing collides when assembled. Put new sizes in as parameters with a comment, so people can adjust them after measuring their own parts.

### Home Assistant

The packages, blueprint, automation and dashboard in [homeassistant/](homeassistant/) have no automated check. Load your change into a real Home Assistant, and if you don't have a sensor fitted yet, turn on **Demo mode** to play a full heat-up and cool-down through it. Say in the pull request which Home Assistant version you tried.

### Renders

The README images come from [tools/mockups](tools/mockups/). If you change the housing in a way you can see, run `tools/mockups/build.sh` or mention in the pull request that the renders need updating.

## Pull requests

- Keep each pull request to one change, on its own branch.
- Say what changed for someone using DabWrong, and how you checked it. Be clear about what was tested on real hardware and what only compiled. Most of the project hasn't been on a real unit yet, so "compiles, not flashed" is a fine thing to write.
- Update the docs that describe the thing you changed, and add a line under **Unreleased** in [CHANGELOG.md](CHANGELOG.md).
- Keep the entity names stable. Dashboards, automations and the session log depend on them, so call it out if a rename can't be avoided.
- Releases, tags and repo settings are done by the maintainer.

## Safety

DabWrong sits under a very hot piece of quartz with a torch nearby. Please keep it that way in every change:

- It's a convenience alert, not a safety device. Never add anything that controls heat, a torch or any other device that could start a fire.
- Don't make the device or the docs sound more accurate or reliable than they are.
- Keep the housing in ASA or PETG and keep plastics, cables and the Atom away from the flame.
- Read [docs/safety.md](docs/safety.md) before changing anything about placement, materials or alerts.

## Writing and naming

- Follow the voice in [brand/README.md](brand/README.md): plain, a little wry, never joking about safety, and always the number with a space before the unit (252 °C).
- Don't name any commercial product DabWrong is compared with, in code, docs, issues or images. Call them "competitor devices".
- Credit anything you borrow and keep it MIT-compatible.

By contributing, you agree that your work is released under the [MIT licence](LICENSE).
