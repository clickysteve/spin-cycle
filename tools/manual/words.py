"""What the manual says. build.py lays it out for paper, and web.py for the web page."""
tag = "Sound goes in. Sound goes round. Sound comes out clean."
lead = "Spin Cycle cuts up whatever you play, turns the pieces into clothes, and puts them in the wash."
story = [("It gets chopped", "At every hit it hears, or in time with your song."),
         ("The pieces are clothes", "Bass makes jeans. Treble makes socks. Up to sixteen go round at once."),
         ("They fall about", "Real gravity, real water, three paddles, and each other."),
         ("They play when they land", "So the rhythm is the washing falling over.")]
steps = [("Put it on something with hits in it.", "Drums are best to start with. It opens on Cottons, half wet."),
         ("Click through the programmes.", "All twelve. They behave very differently."),
         ("Turn ONE TURN to By hand", "and sweep SPEED from 40 up to 1200. That is most of what there is to know."),
         ("Lock the door", "when you hear something you like. It keeps that load for good."),
         ("Kick it.", "")]

# kind, colour, name, what makes one, how it behaves, which sound the web page throws in
garments = [(4, 4, "Jeans", "Bass, more than a sixth of a second of it", "Heavy. Drops like a stone and shoves everybody else out of the way. Bass notes, and most kick drums.", "bass"),
            (3, 7, "Jumper", "Short, thuddy bass", "Heavy as well, but smaller. A kick with something close behind it.", "kick"),
            (0, 0, "Sock", "Short and bright", "Weighs nothing. Goes wherever it is sent. Most hi-hats are socks.", "hat"),
            (1, 1, "Undies", "Short and middling, or long and bright", "Light, and always turning up on top of something. Snares, mostly.", "snare"),
            (2, 2, "T-shirt", "Middling, and a bit longer", "Falls about the way you would expect. Notes, words, plucks.", "pluck"),
            (5, 3, "Towel", "Anything over half a second, near enough", "Big, slow, and takes up half the drum. Chords and long notes.", "chord")]

speeds = [("Tumbling", "Under 61 rpm", "Things go up the side, lose their grip and fall. The order is shuffled every time round."),
          ("Stuck to the wall", "61 rpm and up", "They can't fall any more. Each one plays as it goes past the peg, in the same order every turn: a loop."),
          ("A blur", "Several hundred", "The loop goes by too fast to hear as a rhythm. It turns into a note, and SPEED tunes it.")]
speed_sum = "Six things at 900 rpm go past the peg 90 times a second. That is a low F sharp, near enough."
speed_why = "61 rpm is not a setting. It is where a drum 48 cm across pushes outwards as hard as gravity pulls down. Turn GRAVITY down and things stick sooner."

# in the plugin's order: what to listen for, and what suits it
programmes = ["Start here.", "A small crackle after everything.", "Pads out of almost anything.", "Backs and forths, very softly.", "One chord in, an evening out.", "Doom, and good for the planet.",
              "Fills, all the time.", "The bubbles are not a bug.", "Sevens and threes, from side to side.", "Four bars of build. It lets go at the end.", "Every landing is several.", "Do not call us."]

additives = [("water", "Water", "Under water, everything is muffled and slow. It drifts instead of dropping, and plays when it bobs up. At high speeds the water is flung round the wall, and so are they."),
             ("suds", "Suds", "Foam is a soft haze around everything. Bubbles are tiny specks of your sound, and they pop one or two octaves up. The rougher the wash, the more you get."),
             ("heat", "Heat", "Hot washes shrink things, a step at a time, each time they land. Cold ones stretch them. Between 20&deg; and 40&deg; nothing happens."),
             ("softener", "Softener", "Rounds off the front and back of every piece, and calms down the static and the bounce. Plenty of it turns drums into weather.")]
heat = [("0&deg;", "an octave down"), ("5&deg;", "a fifth down"), ("12&deg;", "a fourth down"), ("20&deg;", "no change"), ("41&deg;", "a fourth up"), ("60&deg;", "a fifth up"), ("80&deg;", "an octave up")]

ironing = [("IRON at 0%", "Things play exactly when they land. It sounds like something falling downstairs, in a good way."),
           ("IRON at 60%", "Leans on the beat without standing on it. This is where it starts."),
           ("IRON at 100%", "Everything waits for the next line of the grid, one at a time, so a heap falling over comes out as a run.")]
timing = [("Chop by", "Where the scissors go. <b>When it hears a hit</b> follows the playing. The rest cut in time, which is best for chords and voices."),
          ("One turn", "How long the drum takes to go round, in time with your song. The physics speed up with it, so a pattern stays a pattern when you change the tempo."),
          ("Iron to", "The grid. Sixteenths are safe, triplets are not."),
          ("New washing", "How much of what comes in gets into a full drum. At 0% it keeps what it has and ignores you.")]

wear = [("shrink", "Shrinking", "HEAT over 40&deg;. Smaller clothes, higher notes: a fourth, a fifth, then an octave.", {"heat": 90}),
        ("inside", "Inside out", "INSIDE OUT is how easily a knock turns something round. You can see the label. It plays backwards.", {"insideOut": 100}),
        ("run", "Colour run", "When two pieces knock together, each one plays with some of the other in it. You will never get it out.", {"colourRun": 100}),
        ("fade", "Fading", "FADE wears things a little thinner each time they play. In the end they are taken out and hung up.", {"fade": 60}),
        ("wobble", "An uneven load", "The whole machine shakes, worst at about 270 rpm, and WOBBLE is how much the pitch goes with it. The cat minds.", {"wobble": 90, "turn": 0, "speed": 270}),
        ("static", "Static cling", "On Synthetics, things stick together. One lands and sets off whatever is stuck to it.", {"programme": 1, "water": 0})]

pockets = [(1, "Loose change", "Four coins. They sink, they rattle, and each is worth a different note."),
           (2, "House keys", "So that's where they were."),
           (3, "A rubber duck", "Floats. Squeaks when it hits something, higher if it hits it hard."),
           (4, "A brick", "Weighs as much as everything else put together. Bad for the rhythm, the bearings and the cat.")]
planets = [("Space", 0, "Nothing ever lands."), ("The Moon", 16, "Long, slow arcs."), ("Mars", 38, "Like Earth, but not in a hurry."), ("Earth", 100, "Where most washing is done."), ("Somewhere awful", 200, "Straight down.")]

hands = [("grab", "Grab something", "Drag a piece, fling it, drop it. It plays when it lands, so you can play the machine by hand."),
         ("peg", "Move the peg", "Things stuck to the wall play as they pass it. Drag it round the door. Shift snaps it, and a double-click puts it back on top."),
         ("lock", "Lock the door", "Click the handle. Nothing goes in or out, and what is in there goes round for ever. It is saved in your song."),
         ("kick", "Kick it", "Everything flies up, and comes down again more or less at once. An instant fill. Can be automated."),
         ("line", "The washing line", "The last eight things to come out. Click one to throw it back in."),
         ("dip", "Lucky dip", "Settings that nobody has thought of. Right-click it to go back, up to thirty times.")]

cycle = [("Fill", 0, 12.5, "Half speed. The water comes up."), ("Wash", 12.5, 50, "The programme you picked, as it comes."), ("Rinse", 50, 75, "The water goes out and comes back, twice."), ("Spin", 75, 97, "It drains, then doubles in speed again and again, up to sixteen times as fast."), ("Stop", 97, 100, "Everything falls off the wall. Then it starts again.")]
cycle_words = "WHOLE CYCLE takes 4, 8, 16 or 32 bars. It follows the song, so bar one of the cycle is always bar one."
cycle_tip = "Set it to 16 bars with the door locked and it is a build, a drop and a breakdown, from one bar of drums."

presets = ["How it comes out of the box.", "Drums, shuffled, dead on the grid.", "One loop, on repeat, from a drum that is hardly there.", "Small, soft, half there.", "Eight times slower. Float.", "Long warm threads of whatever you play.", "The last four bars before the drop.", "Fill, wash, rinse, spin.",
           "Late for something.", "Every piece ends up in every other piece.", "Everything an octave up, eventually.", "Low, slow and stiff.", "Backwards, more or less.", "Crackle.", "Bubbling, and overdriven.", "Echoes that change sides.", "Rubber.", "Everything takes its time to come down.",
           "You know what you did.", "Percussion you did not pay for.", "Has a duck.", "Too fast to be a rhythm. Tune it with SPEED.", "Worn thin. Goes away if you stop.", "Error."]

recipes = [("New drums from old", "Drums", ["Load <b>Tumbled Beat</b>.", "Wait for a bar you like and <b>lock the door</b>.", "Now move the <b>peg</b>, the <b>speed</b>, and <b>one turn</b>. Same drums, new pattern."], {"preset": 1, "source": 0}),
           ("A choir from one chord", "Keys, or a voice", ["Load <b>Left To Soak</b>.", "Play a chord and stop.", "Turn <b>new washing</b> down, and it will go on thinking about it."], {"preset": 4, "source": 1}),
           ("A build with no risers", "Anything", ["Load <b>Final Spin</b>.", "It climbs for four bars, then lets go.", "Bring <b>gravity</b> up on the last beat."], {"preset": 6, "source": 0}),
           ("The machine as an oscillator", "One drum hit", ["Load <b>Buzzing Drum</b> and lock the door.", "Automate <b>speed</b>. It is pitch now.", "Put a <b>brick</b> in, if it is too clean."], {"preset": 21, "source": 0}),
           ("Slow-motion laundry", "A tune", ["Load <b>Moon Laundry</b>.", "Turn <b>iron</b> down to nothing.", "<b>Kick it</b> now and then."], {"preset": 17, "source": 2}),
           ("Ruin a whole mix", "Your nearly finished track", ["<b>Fault E18</b>, <b>mix</b> at about 30%.", "Automate the mix up for one bar.", "Put it back before anybody hears."], {"preset": 23, "source": 3})]

faults = [("E01", "Nothing comes out", "It only plays what you put in. Play something, and check MIX."),
          ("E03", "It stopped when the song did", "With the door locked it waits for the song. Unlock it, or press play."),
          ("E07", "It keeps changing", "That is New Washing. Lock the door, or turn it down to 0%."),
          ("E09", "It is not in time", "IRON to 100%, and CHOP BY to something with a number in it."),
          ("E11", "It is too much in time", "IRON to 0%. ONE TURN to By hand. Open a window."),
          ("E14", "SPEED does nothing", "ONE TURN is in charge. Turning SPEED takes over from it."),
          ("E16", "It is clipping", "At 50% MIX you get all of the dry sound and all of the wet. Turn LEVEL down."),
          ("E18", "Call an engineer", "That is a programme. It is meant to do that."),
          ("E22", "There is a cat on it", "Leave the cat where it is.")]

legend = ["What came out. Click one to put it back in", "Presets, and your own", "The powder drawer, as full as SUDS", "What is going on", "The programme dial", "The cat", "The peg", "The washing. Grab it", "The water. Drag it up and down", "The handle. Locks the door", "The boot. Kick it",
          "The twelve programmes", "Where it cuts, how fast, how neat", "What the wash is like", "What happens to the clothes", "Dry, washed and how loud", "Lock, kick, and lucky dip"]
