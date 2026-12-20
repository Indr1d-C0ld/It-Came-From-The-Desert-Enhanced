# It Came From the Desert Enhanced

**Segnale 57 · Episode 042 · Voices in the Night**

[Guida in italiano](README.it.md) · [Build from your copies](#build-from-your-copies) · [First evening](#your-first-evening) · [Research notes](docs/RESEARCH.md) · [GPLv3](LICENSE)

![Sunset at the gas station, with a meteor streaking over the desert](enhanced/scena.png)

A meteor crosses the desert. A caller swears the ground is moving. By the time the night shift starts, two people who were supposed to be on opposite sides of town are standing at the same window.

This is an unofficial, playable reinterpretation of Cinemaware’s *It Came from the Desert*. You have fifteen days to investigate a giant-ant invasion. The town has its own plans. Follow the emergency calls, spend an evening earning someone's confidence, or stay out past curfew to find out who is lying.

> **Source release.** You need the supported Amiga and DOS data to build the full game. This repository includes the new game code, original project artwork, extraction tools and tests. The commercial game files, extracted archives, complete translated script and compiled game are excluded. [See the input manifest](analysis/inputs.tsv).

## A town with plans of its own

| System | What happens in play |
| --- | --- |
| 38 residents | People travel, work, rest, help friends, confront rivals and remember how you treated them. |
| Personal stories | A six-digit reel number selects partners, clues, secrets and starting traits. Stress, courage and solidarity can change over time. |
| Evidence | Compare a photograph with a letter. Check whether a witness could have made the trip by taking a shortcut. Decide what to do with the object you find. |
| Local investigations | Residents may recover a gate log, identify a truck driver and resolve an accusation while you are busy elsewhere. |
| Emergency response | Fires, occupied sites and road closures compete for time. An early warning can save a night worker even if the building is lost. |
| Weather | Check the KBUG forecast at 09:00, 15:00 and 21:00. Dust and thunderstorms can delay work trips. |
| The invasion | Organize the watch, respond to radio calls, deploy resources and investigate the nest. A lead passed to Wells can change a battle. |
| Outcomes | Read individual epilogues and revisit the night notebook. The objectives screen tracks 64 achievements. |

### After curfew

![The playable night street with four buildings, illuminated upstairs windows and the telephone operator's schedule](docs/images/notte042.png)

The hotel, the *Star*, the pub and KBUG share a single 480 × 270 panorama. Upstairs lights track the people attending scheduled meetings. A room can go dark as someone leaves and light up again at the destination.

* Call the operator for times and routes. Warn someone early enough and the meeting is canceled. The person left waiting remembers.
* Drive, walk, or follow a departure. Walking saves fuel. Dust, storms and infested streets can cost you time or sleep.
* Listen at the right window for fifteen minutes. Approaching directly carries a one-in-four risk of being spotted. Following first avoids that risk.
* Keep the secret or take it to the *Star*. Publication costs trust and adds two points to the following day's watch, once per night.
* Go home by midnight. Staying out until 22:40 costs thirty minutes the next morning. At 23:30 the cost rises to an hour. Other setbacks can increase the total to two hours.

<details>
<summary>A conversation at the pub · contains a story spoiler</summary>

![Two upstairs windows lit at the pub after a successful tail](docs/images/segreto042.png)

</details>

### Rooms that remember

Seven domestic settings serve the main cast. Three additional night workers have their own rooms. Look for an object on the desk, a suitcase left after an evacuation, or a mourning ribbon on a photograph. Return on another evening to finish a file or simply listen.

| Otis Bell · radio | Ruth Vega · photography | Iris Ward · botany |
| --- | --- | --- |
| ![A radio repairman's cabin and tape reel](docs/images/ricordo040-0.png) | ![A photographer's darkroom and negative](docs/images/ricordo040-1.png) | ![A moonlit greenhouse and pressed flower](docs/images/ricordo040-2.png) |

The visual direction is detailed VGA-era pixel art. The new room backgrounds use 320 × 200 indexed images. The street uses a separate 256-entry palette. The browser composites lighting, silhouettes, portraits and interface elements, so the complete screen can exceed 256 colors.

## Build from your copies

### 1. Prepare the tools

The tested environment is Linux with Node.js 26, npm, Python 3.13, QEMU user-mode emulation and Chromium. Use Node.js 22 or later. Make sure `qemu-m68k` is on PATH. The optional Ghidra analysis has its own [setup notes](docs/RESEARCH.md).

```bash
git clone https://github.com/Indr1d-C0ld/It-Came-From-The-Desert-Enhanced.git
cd It-Came-From-The-Desert-Enhanced
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
npm ci
```

### 2. Supply the original data

Keep the directory names and case shown below. The three ZIP files each contain one 901,120-byte Amiga OFS disk image. The DOS directory includes subdirectories. Keep the ZIPs intact.

```text
pre_assets/
└── It Came From the Desert/
    ├── Amiga/
    │   ├── It Came from the Desert_Disk1.zip
    │   ├── It Came from the Desert_Disk2.zip
    │   └── It Came from the Desert_Disk3.zip
    └── desert/
        ├── SHELL.EXE
        ├── 2/
        └── …
```

The [manifest](analysis/inputs.tsv) lists all 243 paths, sizes and SHA-256 digests. The build checks them before extraction. A different edition or repacked ZIP may have a different digest. Use trusted copies and keep Python assertions enabled. The research pipeline executes selected instructions from the supplied data under QEMU.

### 3. Compile and play

```bash
python3 analysis/scripts/check_inputs.py
npm run build
xdg-open enhanced/LeVociDellaNotte.html
```

Open the resulting HTML directly in a modern browser. It works offline. The other generated HTML files are intermediate builds and individual scenes. The public source tree contains HTML templates that require the build step.

**Languages.** The enhanced interface and original project stories include Italian and English. Lines imported from the commercial script fall back to English. If you have a compatible local Italian script, place it at `analysis/i18n/story.it.json` before building. It must preserve the structure of the generated `analysis/research/story.json`.

**Saves.** Save and load in the same browser profile and file location. Edition 042 stores the reel number and decision log under its own versioned keys. The night screen also has a Save button. Clearing browser storage can erase saves.

## Your first evening

For a repeatable introduction, use reel **195707**. The screenshots use the Italian interface.

1. Open **Gente del posto**, choose Norma and locate her on the map. Travel to the *Star*.
2. Listen to her and arrange a visit for 21:00. Launch a decoy and wait twice.
3. Choose **Esci dopo la visita**. Examine the diary and the photograph, then say goodbye.
4. You should arrive at the hotel at 21:40. Call the operator and follow Nick. Decide for yourself what to do at the pub.

You can also select **After curfew** during the day and go straight to the night street. Outings are optional. The street is a four-stop district. The tactical campaign still resolves its evening balance separately.

## Test and explore

```bash
npm test
npm run test:all
npm run research
```

Browser tests use `/usr/bin/chromium` by default. Override it with `CHROMIUM_PATH`. Run the build first. The night test exercises 130 simulated nights across 60 seeds, including five runs through the final night. It checks missed meetings, private and public decisions, travel, fatigue, replay, saving mid-outing and the narrow English layout.

| Start here | Purpose |
| --- | --- |
| [build.sh](build.sh) | Check inputs, extract data and assemble the offline edition |
| [enhanced/pack.mjs](enhanced/pack.mjs) | Assemble the campaign, minigames and successive edition modules |
| [enhanced/town-core.js](enhanced/town-core.js) | Schedules, relationships, decisions and project progress |
| [enhanced/climate041.js](enhanced/climate041.js) | Weather, morale and return visits |
| [enhanced/after042.js](enhanced/after042.js) | Meeting schedules, time, fuel and consequences |
| [enhanced/street042.js](enhanced/street042.js) | Pixel art panorama, actions, lights and notebook |
| [analysis/scripts](analysis/scripts) | Formats, location tables and QEMU checks |
| [analysis/rea](analysis/rea) | Reproducible REA commands using the Ghidra provider |

## Contributing

For a gameplay issue include the reel number, day, language, build tag, browser and shortest action sequence that reproduces it. For a build issue include the failing step and tool versions. Keep game archives, extracted data, compiled HTML and personal paths out of issues and pull requests.

## Credits and license

* Original game and setting by Cinemaware. This independent fan project is unaffiliated with the original publisher.
* Enhanced edition maintained by [Indr1d-C0ld](https://github.com/Indr1d-C0ld). New project artwork includes AI-assisted assets prepared for indexed rendering.
* Original project contributions are distributed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). Original game materials, names and third-party tools remain with their respective owners. This repository grants no license to the commercial game data.
