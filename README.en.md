# Segnale 57

[Italiano](README.md) · **English** · [Download](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest) · [Modding guide](docs/MOD.md) · [Technical research](docs/RESEARCH.md) · [License](LICENSE)

[![Release](https://img.shields.io/github/v/release/Indr1d-C0ld/Segnale-57?label=release&color=c85a44)](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest) ![C++20](https://img.shields.io/badge/C%2B%2B-20-3c4a78) ![SDL3](https://img.shields.io/badge/SDL-3-3c4a78) ![Windows, Debian, Linux](https://img.shields.io/badge/Windows%20%C2%B7%20Debian%20%C2%B7%20Linux-x86--64-7a3352) ![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-6d4c5c)

Nevada, 1951. A meteor falls in the desert near Lizard Breath, and something starts digging. You have fifteen days to find out what it is, win over a town that doesn't believe you, and stop it.

**Segnale 57** ("Signal 57") is an unofficial tribute to *It Came from the Desert* (Cinemaware, 1989): a new engine in **C++20 and SDL3**, 960 × 540 pixels in 256 colors, that starts from that story and widens it. The town lives its own life, roads have real distances, and the colony adapts to how you play. In Italian and English, fully offline.

![Biff calls about the drive-in](docs/immagini/en/call.png)

> **The original disks are required.** The game does not contain Cinemaware's files: on first run it asks for the three disks of the Amiga version and builds the faces, backdrops, sounds and music from them. [How it works](#first-run).

| | |
|---|---|
| **The campaign** | three acts, five contacts, six anomalies, end-of-act tests, several endings, one of them secret |
| **The valley** | 36 sites with their own hours and jobs, travel measured in minutes, 36 KBUG emergencies, a colony on the move |
| **The town** | 38 residents with moods, projects, ties, secrets, evening visits and an epilogue each |
| **Seven minigames** | hospital escape, car duel, knife fight, house fire, biplane, convoy, rescue; plus the descent into the nest |
| **Music** | 17 pieces, from the original Amiga scores and the DOS sequences for the Roland MT-32 |
| **Records** | annals, graphs, records, albums, rosters and 286 achievements, each with its own icon |
| **Settings** | display, sound, 25 remappable actions, gamepad, speed from 25 to 200 percent |
| **Mods** | readable files, 714 pictures to study and copy from inside the game, four examples included |

## Contents

- [Download](#download) · [First run](#first-run) · [Controls](#controls)
- The game: [the valley](#the-open-valley), [the town](#the-town), [the colony](#the-colony-adapts), [Neptune](#neptunes-daughter), [the nest](#in-the-nest)
- The minigames: [hospital](#at-the-hospital), [Ice](#ices-challenge), [duel](#the-drive-in-duel), [fire](#the-burning-room), [flight](#wings-over-the-valley), [convoy](#sand-front), [rescue](#the-road-back)
- [Music, annals, achievements](#music-annals-achievements) · [Settings](#settings-speed-gamepad) · [Mods](#mods)
- [Building](#building) · [The recipe](#the-recipe-a-game-without-the-games-files) · [The engine](#inside-the-engine) · [Tests](#tests) · [Questions](#frequently-asked-questions) · [Rights](#rights)

## Download

Packages are on the [releases](https://github.com/Indr1d-C0ld/Segnale-57/releases/latest) page.

| System | File | How to start |
|---|---|---|
| Windows 10 (1903 or later) and 11, 64-bit | `segnale57-0.99.0-windows-x86_64.zip` | extract the whole folder, open `segnale57.exe` |
| Debian 13 and derivatives, amd64 | `segnale57_0.99.0_amd64.deb` | `sudo apt install ./segnale57_0.99.0_amd64.deb` |
| Other recent Linux systems, x86-64 (glibc 2.38 or later) | `segnale57-0.99.0-linux-x86_64.tar.gz` | extract, run `./segnale57` |

`SHA256SUMS.txt` holds the checksums. The Windows program is not signed, so SmartScreen may show a warning the first time.

## First run

![The screen that asks for the disks](docs/immagini/en/first-run.png)

The game asks for the **three Amiga disks** of *It Came from the Desert*, English version, as 901,120-byte `.adf` images. Any file name will do, loose, in subfolders or inside a `.zip`.

1. Drop the folder on the window, or press **Choose the folder**.
2. The three floppies fill in as they are recognized.
3. Press **Play**. This is done once and takes a couple of seconds.

The **`.MID` files of the DOS version** are optional: if they are in the same folder you get that music as well, otherwise you keep the Amiga version.

There are two other ways: a folder named `originali` next to the program, which is read automatically, or the command line:

```bash
./segnale57 --importa /path/to/the/disks
```

Disks are recognized by content, through their SHA-256:

| Disk | SHA-256 of the `.adf` image |
|---|---|
| 1 | `5197cba52b42d6736685a48cd2a86f7d663bcd073c56b123647aa5463b017e69` |
| 2 | `c82c939c52708965b43ab944efe0d258010f4e5cf77bd838499dc9f171d224be` |
| 3 | `8c41a158f49dda7465484342633afde8799c467534e2ca9fd0e26db822e74060` |

Nothing leaves your computer. Saves, settings, mods and the extracted resources live in `~/.local/share/Melchior/Segnale57/` on Linux and `%APPDATA%\Melchior\Segnale57` on Windows. If a new version changes the recipe, the game looks for the disks where they were last time.

## Controls

| Key | Action |
|---|---|
| 1–9, arrows and Enter, mouse | choose |
| M or Tab | valley map |
| K, C, R | KBUG radio, colony march, valley logbook |
| P | the town: people, bonds, tapes, rumors, fires, files, shadows, newspaper |
| J | notebook: trust, answers ruled out, diary (↑ ↓ to browse) |
| H | hide the panel and look at the scene |
| L | Italian / English |
| F1 | how to play |
| F2, F3, F4 | achievements, annals and statistics, music and sound |
| F5 / F9 | save / load |
| F8 | mods |
| F10 | settings, even in the middle of a minigame |
| F11 | full screen |
| Esc | menu |

| | |
|---|---|
| ![Defending the waterworks](docs/immagini/difesa.png) | ![The map](docs/immagini/mappa.png) |
| ![Aiming](docs/immagini/mira.png) | ![An anomaly](docs/immagini/anomalia.png) |
| ![The miner of shaft nine](docs/immagini/minatore.png) | ![The queen's chamber](docs/immagini/regina.png) |

*Some screenshots on this page show the Italian version. Every text in the game exists in both languages.*

### The open valley

Each turn is worth five hours. You can use one of the scripted choices, which ends the turn, or get in the truck and drive around the valley's thirty-six sites minute by minute. Whatever you do out there counts in both cases.

![The map, the jobs at home and today's hours](docs/immagini/en/valley.png)

| What | How it works |
|---|---|
| **Travel** | Distances are real and sites have opening hours. Every day sand, broken-down vehicles, floods or debris slow one area; if a detour pays off, the map suggests it |
| **Jobs** | Every site has its own, different from the others, or a search for spare parts. Once per act |
| **Mobile workshop** | Two parts and one hour give you a charge, a reinforced district, or a new base camp to start from each morning |
| **People** | The five contacts have their own day and you see them travel. You can work with them or give them a ride |
| **KBUG** | One or two emergencies a day, thirty-six in all. The crew on duty reaches only one: you can redirect it once, or go yourself. A site nobody reaches is closed the next day |
| **Elmer** | On day 9 an ant chases him on the south-west cone. Save him, and from the next day he fills cans: a long flame in the nest, or a generator that strengthens a district |
| **Colony** | Every day a column leaves one site for another. At 18:00 a watch tries to stop it: it takes trust, charges or a barricade. You can free occupied sites, and place a lure to decide where it goes tomorrow |

| Key | Action |
|---|---|
| Arrows or click | pick a site; a second click leaves for it |
| G | next site that matters today |
| 1–9, E and Enter | run an entry, scroll the entries |
| Space | back to where you are; if you are there already, wait five minutes |
| K | KBUG radio: calls, watch, and where the others are |
| C | colony march |
| R | logbook |

Sites are crowded downtown, so the map opens a lens. The second help page (F1, then M) explains the signs.

The **logbook** counts trips, hours at the wheel, jobs, emergencies, watches and freed sites, day by day. The **valley passport** collects the 36 sites, 36 jobs and 36 emergencies handled in person, and carries over between games.

| | |
|---|---|
| ![On the road](docs/immagini/valle-viaggio.png) | ![The colony march](docs/immagini/valle-colonia.png) |
| ![Dusty on KBUG](docs/immagini/en/radio.png) | ![Elmer and his can](docs/immagini/elmer.png) |
| ![Logbook and passport](docs/immagini/registro-valle.png) | ![The lens over downtown](docs/immagini/valle-sera.png) |

### The town

Thirty-eight people live in the valley on their own terms: they have schedules, moods, energy, a project to finish, someone they love and someone they can't stand. Each evening they remember what happened, and the next day they act on it. P opens nine pages; press it again for the next one.

![Biff on the people page](docs/immagini/en/resident.png)

| Page | What it holds |
|---|---|
| **People** | Everyone's face, place, mood, plan for today, project, friends, rivals and memories. If they are where you are, you can talk or lend a hand. J flips the card to their **personal lead** |
| **Bonds** | The ten relationships among the five contacts, from break-up to complicity, and the favors still owed. They decide how much trust it takes for a backup to cover the day's second call |
| **Tapes** | In each act two contacts give opposite versions of a recording. Believe one on the air, find the evidence and bring them together, or let them settle it |
| **Rumors** | What is being said: the fact, who tells it, in which version and who they heard it from |
| **Fires** | The volunteers' switchboard: what is burning, how badly, who is there and whether they will make it without you |
| **Shifts** | Otis, Ruth and Iris, who work nights where a fire can break out: who is missing, who waits for news, what is left |
| **Files** | The cases that start from visits: photograph, letter, alibi, object, and who to give it to |
| **Shadows** | The three investigations into missing supplies, laid out like the newspaper that covers them |
| **Newspaper** | The morning *Lizard Breath Star*, with the day's facts, photographs and classified ads. Back issues stay available |

- **Listening** lifts someone's mood and earns you a note, to be delivered within three days to the person they are at odds with.
- **Lending a hand** moves their project forward. Together with listening it leads to a **secret**: keep quiet until the next evening and receive a spare part, or tell the wrong person and lose that friend for good.
- **A tape's trail** becomes KBUG's second call the next morning. What you recover can clear up the next tape, or open a gallery on the nest radar: on that level the radar shows every ant.
- **Personal leads.** Everyone has an object to recover, hide or deliver, and a day to meet someone. A clue somewhere in the valley says when; a confidence says with whom. Knowing both helps it end in a pact instead of a break-up. Whoever fails may bring someone else's lead forward.
- **The grapevine.** Facts travel by word of mouth, and people with a grudge tell them cropped or reversed, about you too: the opinion that forms brings people closer or shuts their doors. You can ask for the source, check on the spot, clear things up in private or tell everyone on KBUG.
- **Neighborhood fires.** Once per act the radio, the newspaper or the lab burns, each with its own furniture. You have until 21:00 to go in, alert the volunteers or cut the power; otherwise it is up to whoever is there, if they are brave enough. A lost room is closed for a day and makes the next fire worse.
- **Visits.** People who know you a little may invite you home at 21:00, and then again. On the table are a diary, a photograph and a letter, and there is time for two. The diary brings you closer and comforts, the photograph counts as the clue to their lead, the letter brings two people back together. Everyone has their own room, a diary page, a cherished object and a portrait on the wall: if the two are on bad terms, the glass is cracked.
- **Files.** Every visit starts a case. Photograph and letter give two places and two times: there is a road between them, and it is up to you to say whether the times add up. What is missing can be found at the Star, by asking or by intercepting the mail. Once recovered, the object can help the watch through Wells, go back to its owner or, if the alibi is false, serve as blackmail.
- **Shadows.** Three times a load for the watch disappears and someone names a name. The gate log says which truck went out, the carbon copy who was driving: together they show whether the witness is covering for a relative, a colleague or a hidden love. You can publish the name or mediate in private. Meanwhile a resident investigates too, and if you wait too long the case closes without you.
- **What remains of us.** If a fire takes a room without warning, whoever was on shift is missing at roll call. You have a day to search in person or send a team; sometimes someone who loves them goes. Those left behind go through grief, may blame somebody, and one day pick up their project again. In the empty house there is an object with another person's secret: keep the promise, or sell it to the Star.
- **Weather and character.** KBUG forecasts morning, afternoon and evening: clear, wind, dust, thunderstorm. Bad weather shows through the windows and delays departures. Everyone has tension, courage and heart, which change with what happens to them and decide who gives up, who helps, who calls.
- **Going back.** On the second visit the room has changed: a suitcase by the door, ash on the panes, a black ribbon, a notch for each evening. What you did not read is still there, or you can stay and listen.
- **After curfew.** At 21:00 you can walk out onto Main Street. Behind the lit windows someone is meeting in secret. The switchboard gives names and times; you can warn, follow, eavesdrop, and then keep quiet or tell the Star everything. The car drinks gas, walking is slow, and there are ants in one alley. Stay out late and you wake up late.
- **What became of them.** When a game ends every person has an epilogue, written from what happened to them.
- **The weight of bad days.** Whoever has had one carries it until somebody helps. Relatives and colleagues phone, two old flames meet in secret, and those who notice take offense.
- If a call goes uncovered but someone is already there, they may handle it.

| | |
|---|---|
| ![The bonds among the five contacts](docs/immagini/legami.png) | ![A disputed tape and its trail](docs/immagini/nastri.png) |
| ![The Lizard Breath Star](docs/immagini/giornale.png) | ![Who tells the story, and who told them](docs/immagini/voci.png) |
| ![Ice's personal lead](docs/immagini/pista.png) | ![The switchboard: the radio is on fire](docs/immagini/centralino.png) |
| ![An evening at Biff's](docs/immagini/en/visit.png) | ![Main Street after curfew](docs/immagini/en/night.png) |
| ![Otis's room the day after the news](docs/immagini/turno-otis.png) | ![Ruth's darkroom](docs/immagini/turno-ruth.png) |
| ![Mac's file: the times add up](docs/immagini/prove.png) | ![The missing gasoline case](docs/immagini/ombre.png) |

### The colony adapts

At the end of days 5 and 10 the colony takes the town's measure, adding up the points of the three districts (twelve at most).

| Points | The colony | Raids over the next five days |
|---|---|---|
| 9 to 12 | strong | one more damage, up to 3; a swarm can break through even if the raid was stopped |
| 5 to 8 | as before | as before |
| up to 4 | weak | one less damage, never below 1 |

The warning sits next to the evening's attack. Games started before 0.98.0 keep the old rules.

![Day 6 with a strong colony](docs/immagini/colonia.png)

The rule comes from a measurement. `engine/strumenti/equilibrio.cpp` plays the same reels as four kinds of player, from careless to expert, each with and without the open valley. Before, good players hardly ever saw the second incursion, and with it the rescue minigame:

| Player, with the valley | Rescues per game, before | after |
|---|---:|---:|
| careless | 2.3 | 2.5 |
| average | 1.3 | 2.4 |
| careful | 0.6 | 2.2 |
| expert | 0.3 | 2.0 |

These are 300 simulated games per kind. Minigame and nest outcomes are drawn at random according to skill, so the ending percentages only make sense as a comparison between two versions of the rules. How a real person does is still to be tested.

### Neptune's Daughter

On the morning of the fifth day Jackie, at the Doc's house, asks for a ride to the hall of the Neptune Society. The man with seahorses on his head is her father, Billy Bob. The scenes use dialogue from 1989 that the game had not shown until now, with the original footage of the four characters.

![Jackie asks for a ride](docs/immagini/en/neptune.png)

| Day | What you choose | Consequence |
|---|---|---|
| 5 | **the key** to the service door | Jackie escapes on her own and is at your house on day 7 |
| 5 | **the liquid** dripping from the shed | the next morning Wells turns it into a charge and trusts you more, but Jackie stays inside |
| 6, only with the liquid | face Billy Bob, or leave | win and Jackie leaves with you; lose and you wake up at Melville; without a win she has to be found at the quarry |
| 7 | listen to Jackie | one frequency of the second act is ruled out; if she is at the quarry it takes the whole morning |

No scene takes time except the quarry. Put it off and the chance is gone: each choice lasts a single day. Billy Bob's knife follows the rules of the duel with Ice, in a hall seen from above with the trident inlaid in the floor, and it can be saved halfway through.

If Jackie has talked, one of the three disputed tapes can be cleared up with her word (*Ask Jackie*, half an hour). Word spreads that she is back, or missing, and the epilogue remembers her. Wells's report is a rule of ours: in the prototype the sample only fed a dossier that does not exist here. Games started before 0.99.0 continue without this episode.

| | |
|---|---|
| ![Billy Bob in the Neptune hall](docs/immagini/nettuno.png) | ![Billy Bob's knife](docs/immagini/nettuno-lama.png) |

### At the hospital

If one of the first three nights does damage, you wake up at Melville on the fourth day. Stay in bed and lose the morning, or escape: take Judy's pass, go down the stairs, leave by the south exit. The first-aid kit is optional and repairs one point in the weakest district.

![Escaping from Melville: flashlights show where the patrols are heading](docs/immagini/ospedale.png)

| Key | Action |
|---|---|
| Arrows or WASD, click on a nearby junction | move |
| Space | wait one move |
| G | Judy's note: shows the right junction, three times |
| P or Esc | pause, save, stay in bed |

Patrols move only when you do. A red junction is where they will stop you; the second time you go back to bed until 15:00. From the menu you can start a practice escape that does not touch the campaign.

### Ice's challenge

On the mornings of days 6, 9, 10, 11, 12 and 14, if the road crosses Hellcats territory, **Challenge Ice** appears among the choices. The two cars race toward each other. When they meet you must be inside the green band: then he is the one who swerves.

![The challenge: in line, with Ice's lights growing in the distance](docs/immagini/en/chase.png)

| Key | Action |
|---|---|
| Arrows or A/D, the two on-screen buttons | steer, holding or tapping |
| Space | brake, while Ice is far away |
| P or Esc | pause |

| Outcome | Consequence |
|---|---|
| Ice swerves | one more charge (four at most) and one point less in today's raid |
| You brake | you lose the morning and resume at 15:00 |
| Crash | you wake up at Melville, and can escape in time to save the morning |

Wind pushes sideways, the car slides and the band narrows with each challenge. Ice remembers how it went before and says so on the radio. At the end a graph shows your path, time in line, countersteering and margin. The notebook records every outcome; three wins change his scene in the ending. A run lasts ten seconds at most and cannot be saved halfway. A series of six challenges is available among the free minigames.

### The drive-in duel

From the day after the first race, in the morning, **Face Ice** appears among the choices. You fight only once. Pick a move for each exchange: the right defense leaves him exposed and gives you your breath back.

![The duel between the headlights of the two cars](docs/immagini/en/duel.png)

| Key | Move | Effect |
|---|---|---|
| 1, ← or → | dodge | avoids the thrust |
| 2 or ↓ | block | stops the slash |
| 3 or ↑ | thrust | costs 2 stamina, takes 3 |
| 4 or Space | slash | costs 1 stamina, takes 1 |
| P or Esc | pause | save, retreat |

There are three paces: **turn-based**, **timed** (2.8 seconds to answer) and **by eye**, where the move is not written and has to be read from his hands.

| Outcome | Consequence |
|---|---|
| You win | Ken trusts you more and today's raid is called off |
| You lose | you wake up wounded at Melville |
| Draw after 18 exchanges, or retreat | you lose the morning and resume at 15:00 |

A final summary counts hits, defenses, counterattacks and delays, exchange by exchange. The outcome stays in the notebook and changes the epilogue. The duel can be saved halfway. Among the free minigames there are four rivals, Nick, Eddie, Billy Bob and Ice, each with their own sequences, colors and lines.

### The burning room

From the second day, on mornings when you have fewer than four charges, **Inspect the sample** appears among the choices. Biff has a stone that burns to the touch. You can warn him, save his notebook, or walk away at no cost.

![The fire: water on the baseboard, foam on the sample, smoke rising](docs/immagini/incendio.png)

| Choice | Fires | If you put everything out | If you lose |
|---|---|---|---|
| Warn Biff | 2 | one more charge | you wake up at Melville with smoke in your lungs |
| Save the notebook | 4 | one charge and one point of Biff's trust | you wake up at Melville with smoke in your lungs |

| Key | Action |
|---|---|
| 1–8 or click | jet on that area; it lands two turns later |
| Space | wait a turn, or fire with free aim |
| F | water or foam |
| E | cut the power |
| G | fan: right, left, off |
| M | guided or free aim (arrows, or mouse and click) |
| R | turn-based or real time |
| P or Esc | pause, save, run |

Heat must not reach 20. Thick smoke hides the numbers: the fan clears it, but fire spreads faster downwind. When the outlet is shorted, water gives you a shock, and three shocks end the game. Foam does not conduct and protects the area, but there are only three charges.

The final report shows hits, shocks, peak smoke, heat turn by turn and what is left of each piece of furniture. The outcome stays in the notebook and changes the epilogue. The fire can be saved halfway. The free minigames include six alarms, from three to eight fires.

### Wings over the Valley

Once per act, on days when a district is at risk, **Fly with Louie** appears among the choices. It takes no time. You take off from the drive-in lot, photograph a column of ants on the march, and get back on the fuel you have.

![Over the fields, with the route on the radar](docs/immagini/en/flight.png)

Each sector costs 1 unit of fuel, 3 where gusts blow. The tank covers the best route with two units to spare. Hand in the photos and the report and notebook show which district will be attacked over the next three days, and for how much damage. Promises made to contacts can still change those plans.

| Key | Action |
|---|---|
| Arrows or click | one sector at a time; at the stick ← → bank and ↑ ↓ throttle |
| Mouse held down | at the stick, the plane follows the pointer |
| R | by sector or at the stick, even in flight |
| Space | photograph |
| F | low, medium, high altitude |
| G | show the best route on the radar |
| M | valley map |
| J | album |
| E, H | in free flight: time of day and wind |
| P or Esc | pause, save, quit |

The **album** collects 27 valley landmarks and the ant column, rated one to three stars for distance, altitude and level wings. It carries over between games. Free flight opens the whole valley with no fuel limit: 60 × 60 sectors, from dawn to night, and any point on the map is a click away.

The photos are also worth one extra jet for the convoy of the same act, so it pays to fly before deploying the tanks.

| | |
|---|---|
| ![The town at night, in free flight](docs/immagini/volo-notte.png) | ![Main Street photographed from low altitude](docs/immagini/volo-foto.png) |

### Sand Front

Once per act, on days when a district is at risk, **Deploy tanks** brings three National Guard tanks to hold the road until a convoy gets through. It costs one turn of the day.

![Three tanks, three lines, two jets](docs/immagini/en/convoy.png)

The battle lasts eight turns, one order per turn. A tank hits the nearest ant on its line; a jet clears a whole line, but there are only two, or three with Louie's photos. Then the ants advance: those under the red bar bite, taking 10 of the 25 armor points. Arrows on the right edge show where reinforcements will come from; in a storm they appear closer.

With every tank safe the night's raid is called off. With one tank lost it does one less damage. With two lost, or a retreat, it goes through.

| Key | Action |
|---|---|
| 1–3 | fire the North, Center or South tank |
| 4–6 | send a jet down the line |
| ↑ ↓ or mouse, Space or click | choose the line, give the order |
| F | cannon or jet |
| G | the sergeant suggests the best order |
| R | turn-based, or real time: seven seconds per order, then the tanks fire on their own |
| J | tank roster |
| P or Esc | pause, save, retreat |

The nine tanks, three per area, have a name, a sergeant and a story. The **roster** counts battles, ants, bites and losses for each and carries over between games; a lost tank comes back with a higher number. The final report also says how many tanks could have been saved. In the free version you choose area, weather, time of day and zero to three jets.

| | |
|---|---|
| ![The convoy gets through](docs/immagini/convoglio-passa.png) | ![The nine-tank roster](docs/immagini/carri.png) |

### The Road Back

When a raid does damage, a swarm can get past the first line, at most once per act. The next day it threatens a second district, and a contact is still out there. **Rescue** takes you to the spot: reach them on foot and bring them back to the van. It costs no turns.

![On foot in the fields, with Ken nineteen steps away](docs/immagini/en/rescue.png)

Four ants move only when you do. From afar they don't see you; once locked on they never let go, and they carry a red bar. You have three wounds, two flares that draw them for nine steps, and eighty steps before dark. The arrows around the Doc turn red where you would be bitten.

Come back together and trust goes up by one and the district is safe. If you fail, give up or don't go, the evening loses a point.

| Key | Action |
|---|---|
| Arrows or click on the field | walk; holding keeps going, but stops before a bite |
| Space | drop a flare |
| U | wait one step |
| G | show a way home |
| R | step by step, or real time: if you stand still, they don't |
| J | the signatures on the seat |
| P or Esc | pause, save, give up |

Each of the five was caught out there for a reason of their own, with their own vehicle nearby, and once reached helps in their own way:

| Contact | Help |
|---|---|
| Dusty | the radio carrier stuns the ants for five steps |
| Louie | an extra flare, from the biplane's dashboard |
| Ken | the first bite doesn't count |
| Biff | turns the headlights on: the ants lose the trail and see half as far |
| Wells | a vial of pheromone draws them for ten steps, and flares last longer |

The report draws the way out and back on the map, with flares and bites. **Signatures on the seat** counts outings, returns, best steps, flares and wounds for each contact, and carries over between games. In the free version you choose area, contact, time, weather and two to six ants.

### In the nest

On the last night, **Enter the nest** opens two levels to play. Every test passed is worth one life, two bursts and six seconds of escape; every promise kept, one more burst from the miner.

| Key | Action |
|---|---|
| Arrows or WASD, click on scene, radar or map | move |
| G | follow the trail to the goal, or stop |
| Space | flamethrower, at the nearest ant |
| F | long or short burst (half the fuel, half the range) |
| E | go down, set the charge, help, climb back |
| R | diversion: the miner on the first level, the radio on the second |
| M | level map |
| P or Esc | pause, save, retreat |

You can save anywhere. Every morning the game also saves on its own, in a separate file. When the window loses focus the game pauses. Every key above except Esc, Enter and the numbers can be changed, and in-game hints follow your choice. Three recorded tapes, the miner safe and the radio on open the secret ending.

### Music, annals, achievements

**Music (F4).** The game's seventeen pieces are all here, in both original versions. The Amiga one reads the Aegis Sonix scores with their sampled instruments; the DOS one plays the sequences written for the Roland MT-32 with sounds synthesized by the engine. *Generic 3* exists only on the Amiga. Music follows the scene: colony, farms, Elmer, Ida, hospital, duels, night. The page has five volumes (master, music, effects, engine, ambience), the choice of version, when to play, a reset, and a jukebox with waveform and levels of the four channels.

![Music and sound](docs/immagini/en/music.png)

**Annals (F3).** Five tabs:

- *This reel*: six day-by-day graphs, including districts, night damage, trust, emergencies, minutes at the wheel and the town's mood. The mouse reads the same day on all of them;
- *All reels*: date, ending, nights, districts, trust, tapes, points, time;
- *Totals and records*: the sum of everything and the best in a single reel;
- *Minigames*: attempts, successes, streaks and records;
- *Your time*: how much went into each part of the game.

Figures are derived from the state of the game: reloading a save does not count twice, and a reel left halfway and resumed remains one.

**Achievements (F2).** There are 286 in nine categories, from bronze to platinum, each with its own 48 × 48 pixel art icon. The gallery shows how to earn them, how far along you are and the four closest. The notice appears during play and waits if it would cover a page. They live in [`data/obiettivi.tsv`](data/obiettivi.tsv), a readable file with instructions at the top: add or change achievements, names, thresholds and icons without recompiling. Mistakes are reported with their line number.

![Achievements](docs/immagini/en/medals.png)

### Settings, speed, gamepad

**F10** opens the settings, from the menu or in the middle of a game. Every entry has an explanation, applies at once, is saved, and can be reset on its own, by page or all together.

![Display settings](docs/immagini/en/settings.png)

- **Display.** The picture fills the window, resized or full screen: in proportion, stretched or by whole multiples. Clean, sharp or soft pixels, scanlines, vertical sync, frame limit, brightness, contrast, saturation, gamma, and colors easier to tell apart.
- **Sound.** A volume for every family, version of the music, mono, sound in the background.
- **Keyboard and gamepad.** Twenty-five actions, two keys each plus one gamepad button. A key already in use moves to the new action, and the game says whom it was taken from. On the gamepad the right stick moves the pointer and the right trigger clicks; rumble and dead zone are adjustable.
- **Game.** Speed from 25 to 200 percent: only the pace changes, never the rules. Real-time runs done in slow motion go into the annals on their own, outside records, streaks and achievements. Autosave never, every morning or after every choice.
- **Interface.** High contrast, message duration, crosshair, pointer, smooth motion.

### Mods

![Mods](docs/immagini/en/mods.png)

**F8** opens the mods: folders of plain data that change words, pictures, sounds, music, achievements, colors, hours and fonts. *Study the game* shows every piece, all 714 pictures included, and copies it into your own mod with one key. A mistake is explained with file, line and reason, and the mod stays off. Mods are exported to a single file and installed by dropping them on the window. Those that change the rules have separate games and annals. Four examples are in [`mod`](mod), and the guide, in Italian and English, in [`docs/MOD.md`](docs/MOD.md).

## Building

You need a C++20 compiler (tested with g++ 14), CMake 3.25, Ninja and SDL3 3.2 or later. On Debian 13:

```bash
sudo apt install g++ cmake ninja-build libsdl3-dev
```

```bash
git clone https://github.com/Indr1d-C0ld/Segnale-57.git
```

```bash
cd Segnale-57 && ./gioca.sh
```

`gioca.sh` builds the first time, then starts the game. If the disks are in a `pre_assets` folder inside the repository, `engine/costruisci.sh` extracts the resources to `data/estratti` right away; otherwise the game will ask for them. That folder is ignored by Git.

| Command | What it does |
|---|---|
| `engine/costruisci.sh` | builds into `engine/build` |
| `engine/costruisci.sh --prove` | builds and runs the [tests](#tests); needs the disks |
| `tools/pacchetto.sh` | makes the Linux, Debian and Windows packages, with checksums |
| `segnale57 --seme N` | starts reel number N, from 0 to 999999 |

`tools/pacchetto.sh` looks for SDL3 in `tools/deps/sysroot`; for Windows it uses llvm-mingw and SDL3 for MinGW, in the locations described in [`tools/windows.cmake`](tools/windows.cmake).

The code, its names and its comments are in Italian.

## The recipe: a game without the game's files

The engine uses material from two sources: ours and Cinemaware's. The first can be distributed, the second cannot. [`data/ricetta.bin`](data/ricetta.bin), 4.8 MB, keeps them apart.

- It is a list of instructions of just two kinds: *write these bytes* and *copy this many bytes from that point on the disks*.
- The bytes written in full are ours: the interiors, portraits and objects drawn for the project, the texts, the tables.
- Everything else is a copy, so without the disks it does not exist. The original backdrops, for example, are 2.2 MB, of which the recipe holds 2,578 bytes of headers and seams.

The game reads the disks on its own, with no external tools: ZIP archives, the Amiga OFS file system with its checksums, the game's archives, LZW compression, bitplane pictures with RLE compression, 8SVX samples. It also computes the network of passages of the six mazes. Finally it checks the fingerprint of the result, which must match, byte for byte, the one the recipe was made from.

The code is in [`engine/grafica/origini.cpp`](engine/grafica/origini.cpp), the tool that writes the recipe in [`engine/strumenti/ricetta.cpp`](engine/strumenti/ricetta.cpp).

## Inside the engine

The campaign is the episode **The Fourth Reel**: three acts, five contacts with their two-part stories, six anomalies, end-of-act tests, endings, the defense with the crosshair, saves, original sound effects. The descent uses the six original mazes.

| Folder | Contents |
|---|---|
| [`engine/nucleo`](engine/nucleo) | Campaign rules. Deterministic: seed and choices are enough to rebuild a game |
| [`engine/grafica`](engine/grafica) | Indexed canvas, fonts, resource archive, disk reader, interpreter for the MovE animations |
| [`engine/app`](engine/app) | The game without SDL, the SDL3 window, test bench, screenshots |
| [`engine/strumenti`](engine/strumenti) | The recipe, the game simulator, the extractor used during development |
| [`engine/piattaforma`](engine/piattaforma) | Icon, Debian and Windows files |
| [`data`](data) | Achievements, help, fonts, recipe |
| [`mod`](mod) | The bundled mods, to use as examples |
| [`enhanced`](enhanced) | Sources of the HTML/JavaScript prototype, episodes up to 042: the reference for the tests |
| [`analysis`](analysis) | Reverse engineering scripts for the Amiga and DOS versions; results in [`docs/RESEARCH.md`](docs/RESEARCH.md) |
| [`tools`](tools) | Packaging |

- **Backdrops** were 320 × 200. The engine triples them with Scale3x, which rounds diagonals without inventing colors, and computes light, dithering and night at full resolution.
- **In the nest** the ground is recomputed at full resolution: walls and stones have a relief that the lamp lights from the side, and rock casts shadows.
- **At the hospital** the two original floor plans are shown pixel by pixel, with neon lights, flashlights and light that stops at walls.
- **On the road** cockpit, mountains and Ice's car are original; sky, asphalt, sand, poles and cacti are computed, with different light for each challenge. The engine's rumble is synthesized.
- **At the drive-in** the fighters are the original figures, enlarged four times with Scale2x; each headlight casts the real shadows of both bodies.
- **In the fire** the flames feed a heat field computed pixel by pixel, which gives tongues of fire, light on the walls and sparks.
- **From the biplane** the valley is the whole original map, 19,200 × 12,000 pixels. Clouds and their shadows, sand in the wind, traffic, birds and night lights are computed.
- **In the valley** the truck follows the drawn roads, traced on the map itself.
- **In town** twenty-seven faces are original, with their mouths and glances; the other eleven come from the prototype, reduced to 48 colors.

Saves remember which episodes were active: a game started before an episode existed continues without it. Album, rosters, signatures and passport live in separate files next to the save, as do annals and achievements (`.annali`), listening choices (`.ascolto`), settings (`.impostazioni`) and the autosave (`.auto`).

## Tests

```bash
engine/costruisci.sh --prove
```

Fifteen of the nineteen tests compare the engine with the JavaScript prototype. They read research tables derived from the originals (`analysis/research` and `enhanced/timetable.json`), which are not included here: building the [`v0.42.0`](https://github.com/Indr1d-C0ld/Segnale-57/tree/v0.42.0) tag with your own Amiga and DOS copies produces them. Without them these tests skip themselves; the application tests only ask for the Amiga disks.

The comparisons play the same games in C++ and with the original JavaScript, and compare the state after every choice, including the ones that must be refused.

| Test | What it compares each time |
|---|---|
| campaign | 3,300 random games, across twenty-four groups of episodes |
| Elmer's reserve, town, rumors, visits, nights, Neptune | 1,000, 500, 300, 300, 300 and 500 games steered toward those episodes |
| nest | 32 expeditions, with a pilot that makes mistakes now and then |
| hospital | 3,000 escapes, and a way out from every start |
| Ice | 1,500 races, each of them winnable |
| duel, fire, flight | 5,000 duels, 1,500 fires, 3,000 flights |
| convoy, rescue | 6,000 battles, 3,000 rescues, and a way home from 1,539 starts |

Four more tests exercise the application:

- **ingresso** tries the first run: damaged files, disks one at a time and all together, with and without the MIDI files; the rebuilt resources must match the extracted ones byte for byte.
- **pagine** checks that the 286 icons are all different, that names and descriptions fit in both languages, that annals add up over 40 interrupted games, and that every piece of music plays and ends.
- **opzioni** and **mod** cover settings, keys, speed, autosave, broken mods, three hundred packages with random bytes and one that tries to write out of place.
- **interfaccia** plays 60 games through keys and clicks, draws every screen, saves and reloads, and checks that the fonts have every letter the texts need.

## The prototype

This repository used to host *It Came From the Desert Enhanced*, an HTML/JavaScript edition built on the original data that reached episode 042. It was the bench on which the rules were born, and the C++ engine is still checked against it. You can find it whole, with build instructions, in the [`v0.42.0`](https://github.com/Indr1d-C0ld/Segnale-57/tree/v0.42.0) tag.

## Frequently asked questions

**"These disks are not from the edition the game knows."** One of the images differs from those in the [table](#first-run): another language, a modified copy, or a save written to the disk. A clean image is needed.

**Is the DOS version enough?** No: graphics and sounds come from the Amiga one. Only the music is taken from DOS.

**Where can I find the disks?** Not here, and not in the issues either. You need your own copy.

**How do I change language?** Press **L** at any time. On first run the game follows the system language.

**A mod blocks the game.** On the second start the game keeps them all off and says which one was on.

**Something is wrong.** Open an [issue](https://github.com/Indr1d-C0ld/Segnale-57/issues) with version, system, reel number, day and what you did. Please don't attach disks or extracted resources.

## What is missing

- The Windows version is tested with Wine, not yet on a real Windows machine.
- The gamepad is tested with simulated events, and nobody has yet listened to the music side by side with the originals.
- Difficulty is measured with simulated games: feedback from players is welcome.

## Rights

Segnale 57 is an independent project by [Indr1d-C0ld](https://github.com/Indr1d-C0ld), not affiliated with Cinemaware or its rights holders. *It Came from the Desert*, its setting, graphics, sounds and music belong to their respective owners; here they appear only in screenshots that illustrate the game.

- Our code and material: [GPL-3.0](LICENSE). Code, texts and new graphics were made with AI assistance.
- Fonts: Terminus Font by Dimitar Toshkov Zhekov, [SIL OFL 1.1](data/caratteri/LICENZA.txt).
- The packages contain SDL3 (zlib license) and, on Linux, sndio (ISC); the licenses are in the `licenze` folder.
