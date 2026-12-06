# Running KiRI on MotorControl

[KiRI](https://github.com/leoheck/kiri) (Kicad Revision Inspector) plots schematic sheets and PCB layers for git revisions of this project and serves a side-by-side diff in the browser.

The project file is `MotorControl.kicad_pro` at the repository root. Generated files go to `.kiri/` (gitignored).

## Image

`leoheck/kiri:latest` (Ubuntu 22.04, built March 2025) ships **KiCad 9.0.0**. This repository is a **KiCad 10** design:

| File | Format marker |
| --- | --- |
| `MotorControl.kicad_sch` | version `20260306` |
| `MotorControl.kicad_pcb` | version `20260206`, `generator_version "10.0"` |

KiCad 9 exits with `Failed to load schematic` / `Failed to load board` and produces no plots. Use the local image `kiri-motorcontrol:kicad10`, which is `leoheck/kiri:latest` plus KiCad **10.0.8** and a one-line KiCad-Diff fix (below). That image is already on this machine.

### Rebuild `kiri-motorcontrol:kicad10`

```bash
docker run -d --name kiri-setup \
  --mount type=bind,source="$PWD",target=/home/kiri/MotorControl \
  leoheck/kiri:latest \
  sleep infinity

docker exec -u root kiri-setup bash -lc '
  cp /etc/apt/trusted.gpg.d/kicad-ubuntu-kicad-9_0-releases.gpg \
     /etc/apt/trusted.gpg.d/kicad-ubuntu-kicad-10_0-releases.gpg
  printf "%s\n" "deb https://ppa.launchpadcontent.net/kicad/kicad-10.0-releases/ubuntu/ jammy main" \
    > /etc/apt/sources.list.d/kicad-ubuntu-kicad-10_0-releases-jammy.list
  apt-get update
  DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends kicad
  apt-get clean
  rm -rf /var/lib/apt/lists/*
'

# KiCad 10 removed PCB_PLOT_PARAMS.SetPlotInvisibleText. KiCad-Diff in the
# image still calls it, so PCB layer plots abort. Skip the call when it is gone.
docker exec -u root kiri-setup python3 - << 'PY'
from pathlib import Path
p = Path("/home/kiri/.local/share/kiri/submodules/KiCad-Diff/kidiff/plot_kicad_pcb.py")
old = "    popt.SetPlotInvisibleText(False)\n"
new = "    if hasattr(popt, \"SetPlotInvisibleText\"):\n        popt.SetPlotInvisibleText(False)\n"
text = p.read_text()
if old not in text:
    raise SystemExit("plot_kicad_pcb.py pattern not found")
p.write_text(text.replace(old, new, 1))
PY

docker commit kiri-setup kiri-motorcontrol:kicad10
docker rm -f kiri-setup
```

Check the toolchain inside the image:

```bash
docker run --rm kiri-motorcontrol:kicad10 kicad-cli version
# 10.0.8
```

## Generate a diff

From this repository. `zsh -ic` is required: KiRI, `kidiff`, and `plotgitsch` are added to `PATH` by `/home/kiri/.zshrc`, and `kiri` is aliased to pass the container IP.

`-t 2` keeps the last two commits that touch the schematic or PCB. `-r` deletes an existing `.kiri/` first. `-l` writes the report and does not start the web server.

```bash
docker run --rm \
  -e TERM=xterm-256color \
  --mount type=bind,source="$PWD",target=/home/kiri/MotorControl \
  kiri-motorcontrol:kicad10 \
  bash -lc 'zsh -ic "cd /home/kiri/MotorControl && git config --global --add safe.directory /home/kiri/MotorControl && xvfb-run -a kiri MotorControl.kicad_pro -t 2 -r -l"'
```

The run already done for this tree compares:

- `9e04fc2` — wider power wires (HEAD)
- `ea35710` — Remove cutout on L2,L3,L4

Each revision is about 37 MB under `.kiri/<hash>/` (checked-out project plus SVG plots). There are 102 commits on `main`. Dropping `-t` walks every commit that changes a schematic or the board and will use on the order of 4 GB. A specific range:

```bash
# inside the same zsh -ic invocation, replace the kiri arguments with:
kiri MotorControl.kicad_pro -g ea35710..9e04fc2 -r -l
```

Other useful flags: `-h` help, `-D` debug, `-S` generate and serve (no browser).

## View the report

Docker port publishing (`-p 8080:8080`) accepts connections on this host and then never returns data. Start the server with host networking so it binds the host's port 8080 directly.

```bash
docker rm -f kiri-motorcontrol
docker run -d --name kiri-motorcontrol \
  --network host \
  --mount type=bind,source="$PWD",target=/home/kiri/MotorControl \
  kiri-motorcontrol:kicad10 \
  /home/kiri/.local/share/kiri/bin/kiri-server \
  -S -p 8080 -i 0.0.0.0 /home/kiri/MotorControl/.kiri
```

Open [http://127.0.0.1:8080/web/index.html](http://127.0.0.1:8080/web/index.html).

The page loads plots from `/<commit>/_KIRI_/sch/*.svg` and `/<commit>/_KIRI_/pcb/layer-*.svg`. A 200 response for the index, one schematic SVG, and `layer-00.svg` (F.Cu) means the report is complete.

Stop the server with:

```bash
docker rm -f kiri-motorcontrol
```

To regenerate while that container is already running:

```bash
docker exec -u kiri -e TERM=xterm-256color kiri-motorcontrol \
  bash -lc 'zsh -ic "cd /home/kiri/MotorControl && xvfb-run -a kiri MotorControl.kicad_pro -t 2 -r -l"'
```

Reload the browser after it finishes. `-r` replaces `.kiri/` in place.
