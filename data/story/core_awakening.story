; The story's pages (D308, D309, D311). More pages can go anywhere: the game shows every page of a part,
; in the order they have here.
;
; PAGE part picture    part: opening, core1..core5 (before a Core), free1..free4 (after it),
;                      fred (he has no disk yet), disk1 (she brings him Boing!),
;                      disk2 (Level Seven's), disk3 (the wild pointer's), boss1 and boss2 (before the last room of Chapters 1 and 2), readme (the Archivist's, before the end),
;                      push and moves (before and after The Screens, --screens)
;                      picture: none, modules (nobody waits), frozen (the ring), core (its module is
;                      the goal), free (its module is free), kathy, fred,
;                      note (a frame of letters)
; The places and the story are storyline draft 2's, Chapters 1 to 5 (owner, 2026-12-27). core1..core5: RAM: and the CPU,
; the Screens, the Beam, Behind the Windows, the Drawers.
; The game draws a page as a README of its chapter's time, from the 1980s to today (owner, 2026-12-25): no
; pictures but Kathy's and Frederick's. The file names in the window are in src/ui/story.cpp and story_later.cpp.
;
; TITLE text           once in a page
; TEXT text            a line; TEXT alone is an empty one.
;                      At most 38 letters; 19 beside kathy and fred, 34 on a note. Lines: 9; 5 under a ring.

; The notes are by C. Who C is, the story never says; the notes hint, more each time, that he is a developer
; (owner, 2026-12-25). He is outside the System, and only Kathy finds what he left in it.

PAGE opening none
TITLE RAM:
TEXT Many tasks live in RAM:.
TEXT When it is your turn you work in the
TEXT CPU, and then you go home again.
TEXT
TEXT The most important go first.
TEXT It goes so fast that nobody notices.
TEXT
TEXT Well, nearly nobody.

PAGE opening modules
TITLE Five who keep it running
TEXT * Exec gives out the turns.
TEXT * Intuition arranges the screens.
TEXT * Graphics draws them.
TEXT * Layers keeps the windows apart.
TEXT * DOS keeps the drawers.

PAGE opening none
TITLE The whisper
TEXT One night a voice went round.
TEXT
TEXT "Hold on to what you have.
TEXT If nobody lets go,
TEXT nobody loses anything."
TEXT
TEXT It sounded like good advice.
TEXT The voice was Deadlock,
TEXT and all five listened.

PAGE opening frozen
TITLE Nobody moves
TEXT Each core component holds what
TEXT the one before it needs.
TEXT So all five wait, in a ring,
TEXT and everybody else waits for them.

PAGE opening kathy
TITLE You are Kathy
TEXT A small task, with
TEXT the lowest priority
TEXT of all. Your turn
TEXT never comes.
TEXT
TEXT Now nobody is
TEXT before you.
TEXT And you hold
TEXT nothing. So go!

PAGE opening none
TITLE Until the morning
TEXT Outside, somebody sees it too.
TEXT In the morning he will switch the
TEXT machine off, and on again.
TEXT
TEXT Then all that is in RAM: is gone:
TEXT your home, your neighbours, you.
TEXT And a file with only a name: Kitty.
TEXT
TEXT Wake them before he does.

PAGE core1 none
TITLE RAM: and the CPU
TEXT Your neighbours stand in the street,
TEXT in the middle of a word.
TEXT Every door says: waiting.
TEXT
TEXT There is light in the CPU.
TEXT Exec froze there,
TEXT in the middle of a turn.

PAGE core1 core
TITLE Wake Exec
TEXT It gives out the turns.
TEXT Each has a way out. Find it.

; The boss: Forbid() stops tasks but not interrupts, and level 7 of the 68000 cannot be masked.

PAGE boss1 none
TITLE Level Seven
TEXT When Exec froze, one interrupt
TEXT still came in.
TEXT
TEXT It never waits for its turn.
TEXT Forbid stops every task,
TEXT but nothing stops Level Seven.
TEXT
TEXT Nothing but a block on its head.

PAGE boss1 none
TITLE Dig
TEXT Walk, and you dig through memory.
TEXT FIRE and an arrow digs the next
TEXT cell without going there.
TEXT
TEXT A block with nothing under it
TEXT shakes, and then it falls.
TEXT It rests on your head, but once
TEXT it falls it crushes you.

PAGE boss1 none
TITLE Two ways to stop it
TEXT It hunts you through your tunnels.
TEXT Drop three blocks on it, or shut
TEXT it in at home with one.
TEXT
TEXT Then it breaks out and digs too.
TEXT Hit it three more times, or take
TEXT its eight bytes.
TEXT Then the way out opens.

PAGE free1 free
TITLE Exec is awake
TEXT "Next! ... Who are you? You are at
TEXT the very bottom of my list."
TEXT
TEXT There are turns again.
TEXT The way to the Screens is open.

PAGE free1 none
TITLE A voice, close by
TEXT "How quiet it was.
TEXT Nobody was ever late.
TEXT
TEXT You will miss that."
TEXT
TEXT When you look round,
TEXT nobody is there.

PAGE free1 note
TITLE A note under the clock
TEXT If you can read this, it boots.
TEXT
TEXT Do not thank me. I only gave them
TEXT names, and hoped they would share.
TEXT
TEXT - C

PAGE core2 none
TITLE The Screens
TEXT There are turns again, and the chips
TEXT notice every click and every key.
TEXT
TEXT They should go to input.device, and
TEXT on from there to Intuition.
TEXT
TEXT But Deadlock broke the lines on the
TEXT way, and none of them arrives.

PAGE core2 core
TITLE Wake Intuition
TEXT It wakes when somebody calls it.
TEXT So bring the lost clicks home.

PAGE boss2 none
TITLE The wild pointer
TEXT A pointer is an address: it says
TEXT where something is in memory.
TEXT
TEXT This one led to Intuition. Deadlock
TEXT changed it.
TEXT
TEXT Now every write through it lands
TEXT somewhere else, and ruins what
TEXT was there.

PAGE boss2 none
TITLE How to put it right
TEXT It looks like the mouse arrow. That
TEXT one is only a picture. This is not.
TEXT
TEXT A frame flashes where it writes next.
TEXT Stay out of it, but stay near.
TEXT
TEXT When it holds still, FIRE: jump on it.
TEXT Each time, one digit comes right.
TEXT After five, get one click home.

PAGE free2 free
TITLE Intuition is awake
TEXT "I see you! I never noticed you."
TEXT
TEXT It opens its eyes on a black screen.
TEXT Somebody has to draw it.
TEXT The way to the Beam is open.

PAGE free2 none
TITLE The voice again
TEXT "They all look at you now.
TEXT
TEXT How long will that last?"

PAGE free2 note
TITLE A note behind a screen
TEXT I drew a cat, to see if I could.
TEXT It ran after the pointer
TEXT all evening.
TEXT
TEXT I should have gone to bed.
TEXT
TEXT - C

PAGE core3 none
TITLE The Beam
TEXT A beam draws the picture, line by
TEXT line, from top to bottom,
TEXT many times a second.
TEXT
TEXT It waits for nobody. So the work is
TEXT shared out, and nobody goes on
TEXT until everybody is there.

PAGE core3 core
TITLE Wake Graphics
TEXT It draws all you see. It knows that.

PAGE free3 free
TITLE Graphics is awake
TEXT "Who let the town look like this?"
TEXT
TEXT It starts to paint at once.
TEXT But the windows fall through each
TEXT other. Somebody is missing.

PAGE free3 note
TITLE A note at the edge
TEXT It was late. It worked once,
TEXT so I went to bed.
TEXT
TEXT If it stops when two of them run
TEXT at the same time, that is on me.
TEXT
TEXT - C

PAGE core4 none
TITLE Behind the Windows
TEXT Somebody has to remember what is
TEXT behind a window. Nobody thanks it.
TEXT
TEXT Some doors here have only one key.
TEXT Take it, use it, give it back.
TEXT
TEXT "Hold on to this one," says the
TEXT voice. "Only until you have the
TEXT next." It sounds so sensible.

PAGE core4 core
TITLE Wake Layers
TEXT It is always behind somebody.

PAGE free4 free
TITLE Layers is awake
TEXT "You looked behind me.
TEXT People seldom do."
TEXT
TEXT Now only DOS still waits.
TEXT The way to the Drawers is open.

PAGE free4 note
TITLE A note under everything else
TEXT My first program on this machine.
TEXT A cat. Only a toy, so I gave it
TEXT the lowest priority.
TEXT
TEXT I could not throw it away.
TEXT
TEXT - C

PAGE core5 none
TITLE The Drawers
TEXT Drawers in drawers in drawers.
TEXT The gates let a few in, and count.
TEXT When it is full you wait
TEXT until somebody leaves.
TEXT
TEXT DOS is here, the last of the five.
TEXT So is the voice, and it is afraid.
TEXT "If nobody lets go,
TEXT nobody loses anything."

PAGE core5 note
TITLE The last note
TEXT I can see you. I cannot reach in.
TEXT
TEXT It is getting light here. I can
TEXT only stop it all, and start again.
TEXT
TEXT You are inside. You can do better.
TEXT
TEXT - C

PAGE core5 core
TITLE Wake DOS
TEXT A process is a task that DOS knows.
TEXT It does not know you yet.

; The Archivist speaks only in the head of a readme (GDD v3).

PAGE readme none
TITLE The Archivist's README
TEXT Short:    No deadlock
TEXT Author:   The Archivist
TEXT Type:     docs/help
TEXT Requires: Patience
TEXT
TEXT Number your locks.
TEXT Take them in order.
TEXT Nobody waits in a circle
TEXT if everybody walks the same way.

; The Screens: Intuition sleeps, so Kathy moves the windows by hand (owner, 2026-12-27).

PAGE push none
TITLE Nobody moves the windows
TEXT Nobody hears the mouse. The windows
TEXT stay where they were left.
TEXT
TEXT But an Amiga has no walls between
TEXT tasks. What is in memory, Kathy
TEXT can reach.
TEXT
TEXT So she pushes them. By hand.

PAGE moves none
TITLE Something moves
TEXT Kathy did not push. The window went
TEXT by itself.
TEXT
TEXT "I hear the mouse again," says
TEXT Intuition. "But I see only you.
TEXT Why is it so dark in here?"
TEXT
TEXT All that pushing used to be
TEXT one click.

; Frederick is a tribute to Fred Fish. Ask his family before a release (owner, 2026-12-25).

PAGE fred fred
TITLE Frederick
TEXT "Oh! Somebody who
TEXT moves. I am
TEXT Frederick.
TEXT
TEXT I keep the disks.
TEXT I copy them, and I
TEXT give them away.
TEXT That is the whole
TEXT idea."

PAGE fred fred
TITLE The lost disks
TEXT "In the Panic my
TEXT box fell over.
TEXT
TEXT A disk rolled
TEXT into the CPU,
TEXT near the end of it.
TEXT
TEXT Bring it, and I
TEXT will start it."

PAGE disk1 fred
TITLE You found it!
TEXT "Number 1121!
TEXT Boing! What a ball.
TEXT Hit my floppies
TEXT with it.
TEXT Arrows push it,
TEXT FIRE kicks it up.
TEXT
TEXT Come back for it
TEXT when you like."

PAGE disk2 fred
TITLE Number 1122!
TEXT "It fell out of
TEXT Level Seven? Ha!
TEXT So that is who had
TEXT it.
TEXT
TEXT Dig all the way
TEXT down. The last
TEXT level you know.
TEXT Mind your head!"

PAGE disk3 fred
TITLE Number 1123!
TEXT "So the pointer
TEXT had it! I looked
TEXT for it everywhere.
TEXT
TEXT Bring the clicks
TEXT home, all the way
TEXT past it.
TEXT
TEXT Watch the address!"
