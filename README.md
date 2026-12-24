# Spin Cycle

Sound goes in. Sound goes round. An audio effect that puts whatever you send it in a washing machine, by AMFAS.

![Spin Cycle](docs/spin-cycle.png)

**[Download for Mac](https://github.com/clickysteve/spin-cycle/releases/latest)** &middot; **[The Owner's Manual (PDF)](docs/Spin-Cycle-Manual.pdf)**

Audio Unit, VST3 and CLAP, for macOS 12 or later on Apple silicon and Intel. Signed and notarised. Open the installer, then restart your DAW.

There is also a page you can wash things on without installing anything, in [docs/](docs/). It runs the plugin's own engine in the browser.

It cuts the sound into pieces, turns each one into an item of clothing, and throws them in a drum with real gravity, water and paddles. A piece plays when it lands. So the rhythm you get out is the rhythm of the washing falling over, and anything that changes how it falls changes what you hear.

## How the washing works
- **Bass is jeans, treble is socks.** Heavy things fall hard and shove the light things about.
- **Clothes tumble at 50 rpm and stick to the wall from about 61**, as they do at home. Tumbling shuffles your sound. Stuck, the pieces go past the peg in the same order every turn, which is a loop.
- **Spin faster still** and the loop blurs into a note.
- **Under water** things are muffled, and drift instead of dropping.
- **Where a piece is in the drum** is where you hear it.
- **An uneven load** shakes the machine, and the pitch with it.

## In the laundry
- **Grab a piece of washing**, drag it, fling it. It plays when it lands.
- **Drag the peg** round the door, to move where stuck things play. Shift snaps it, double-click puts it back.
- **Drag the water** up and down.
- **Click the door handle** to lock it. What is in there goes round for ever, nothing else gets in, and it is saved with your song.
- **Kick it** with the boot. Everything flies up, and comes down again.
- **Click something on the washing line** to throw it back in. That is the last eight things to come out.
- **LUCKY DIP** pulls out settings nobody has thought of. Right-click it to put them back.
- The cat likes the slow programmes.

## Programmes
| | |
|---|---|
| Cottons | Round and round. Things play when they land |
| Synthetics | Static cling: one lands, and sets off its neighbours |
| Wool | Swished gently, and stretched four times as long |
| Delicates | Rocked like a baby. Soft edges, plenty of water |
| Soak | The drum stands still. Things float about and murmur |
| Eco 40-60 | Half the speed, an octave down, takes for ever |
| Quick 15 | In a terrible hurry. Changes direction, stutters |
| Boil Wash | Bubbling over. Hot, loud and very distorted |
| Rinse | Everything echoes |
| Spin | Faster and faster. The pattern sticks, then blurs to a note |
| Tumble Dry | No water. Everything bounces, and bounces, and bounces |
| Fault E18 | Call an engineer. Lurches, sticks, runs backwards |

## Controls
| | |
|---|---|
| CHOP BY | Where to cut: at each hit it hears, or in time |
| ONE TURN, SPEED | How fast the drum goes round, in time or by hand |
| WHOLE CYCLE | Runs an entire wash over 4 to 32 bars: fills, washes, rinses, drains, spins, stops |
| IN A POCKET | Loose change, house keys, a rubber duck or a brick. Makes its own noise, and knocks everything else about |
| LOAD | How many pieces go round at once, up to 16 |
| GRAVITY | From space, by way of the Moon, to twice Earth |
| WATER, SUDS | Suds are a soft haze, and bubbles that pop high up |
| HEAT | Hot washes shrink things up a fourth, a fifth, an octave. Cold ones stretch them down |
| SOFTENER | Softer edges, less static, less bounce |
| NEW WASHING | How much of what comes in gets into a full drum. At 0% it keeps what it has |
| LENGTH | How much of each piece plays |
| IRON, IRON TO | Flattens the timing. 0% is wherever things fall, 100% is exactly on the grid |
| INSIDE OUT | How easily things get turned inside out. Those play backwards |
| COLOUR RUN | Things that knock together end up with some of each other in them |
| FADE | Pieces wear out each time they play |
| WOBBLE | How much the pitch bends as things fly about |
| WIDTH, MIX, LEVEL | At 50% mix, dry and washed are both at full level |

For something in time, turn IRON up and pick a beat for CHOP BY. For something that isn't, do the opposite. *Tumbled Beat* and *Left To Soak* are one of each.

There are 24 presets. SAVE keeps your own in `~/Library/Audio/Presets/AMFAS/Spin Cycle`.

Building and releasing: [BUILDING.md](BUILDING.md).

## Licence
Copyright (C) 2026 AMFAS. Free software under the [GNU AGPLv3](LICENSE): use it, change it and share it, but share your source under the same terms. Music you make with it is yours.

Built with [JUCE](https://juce.com) (AGPLv3) and [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) (MIT).
