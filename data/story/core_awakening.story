; The story's pages (D308, D309, D311). More pages can go anywhere: the game shows every page of a part,
; in the order they have here.
;
; PAGE part picture    part: opening, core1..core5 (before a Core), free1..free4 (after it),
;                      fred (he has no disk yet), disk1 (she brings him Boing!),
;                      boss1 (before Chapter 1's last room), readme (the Archivist's, before the end)
;                      picture: none, modules (nobody waits), frozen (the ring), core (its module is
;                      the goal), free (its module is free), kathy, fred,
;                      note (a frame of letters)
; The game draws a page as a README of its Core's time, from the 1980s to today (owner, 2026-12-25): no
; pictures but Kathy's and Frederick's. The file names in the window are in src/ui/story.cpp and story_later.cpp.
;
; TITLE text           once in a page
; TEXT text            a line; TEXT alone is an empty one. {rooms} is the number of rooms in the Core.
;                      At most 38 letters; 19 beside kathy and fred, 34 on a note. Lines: 9; 5 under a ring.

; The notes are by C. Who C is, the story never says; the notes hint, more each time, that he is a developer
; (owner, 2026-12-25). He is outside the System, and only Kathy finds what he left in it.

PAGE opening none
TITLE One Core
TEXT Long before Kitty, the System ran
TEXT on a single Core.
TEXT
TEXT Hundreds of tasks lived there.
TEXT Each had its turn, then the next.
TEXT It went so fast that nobody queued.
TEXT
TEXT It had always been like that.

PAGE opening modules
TITLE Its five core components
TEXT * Exec gave out the turns.
TEXT * Intuition arranged the screens.
TEXT * Graphics drew them.
TEXT * DOS kept the disks.
TEXT * Layers kept the windows whole.

PAGE opening none
TITLE The Great Panic
TEXT Then a whisper went round.
TEXT
TEXT "Take what you have. Hold on to it.
TEXT Wait for the rest."
TEXT
TEXT It sounded like good advice.
TEXT The one who whispered was Deadlock,
TEXT and all five listened.

PAGE opening frozen
TITLE The System has frozen
TEXT Each core component holds what
TEXT the one before it needs.
TEXT So all five wait, in a ring.
TEXT Nothing crashed. It all just stopped.

PAGE opening kathy
TITLE You are Kathy
TEXT The first process.
TEXT
TEXT You were asleep in
TEXT swap space when it
TEXT happened.
TEXT
TEXT You need nothing
TEXT that they hold.
TEXT So you can move.

PAGE opening none
TITLE Below the System
TEXT Multiple Cores lie there, asleep.
TEXT Each knows one thing that the System
TEXT has to learn.
TEXT
TEXT Go down. Wake them.
TEXT Bring back the core components.
TEXT
TEXT One day there will be a Kitty.
TEXT She will need a System to run on.

PAGE core1 none
TITLE The 68k Core
TEXT They call it the Ancestor.
TEXT
TEXT One Core, and so many tasks.
TEXT Each moves when its turn comes
TEXT and stops when it is over.
TEXT
TEXT Exec froze in the middle of a turn.

PAGE core1 core
TITLE Free Exec
TEXT It gives out the turns.
TEXT Rooms to get through: {rooms}
TEXT Each has a way out. Find it.

; The boss: Forbid() stops tasks but not interrupts, and level 7 of the 68000 cannot be masked.

PAGE boss1 none
TITLE Level Seven
TEXT When Exec froze, one interrupt
TEXT still came in.
TEXT
TEXT It never waits for its turn.
TEXT FIRE stops every task in here,
TEXT but nothing stops Level Seven.
TEXT
TEXT Nothing but a wall.

PAGE boss1 none
TITLE Two ways to stop it
TEXT It comes to you the shortest way.
TEXT Wait at a door until it stands
TEXT on the red x. Then press FIRE,
TEXT and the wall falls on it.
TEXT
TEXT Three hits, and it is gone.
TEXT Or shut it in with the walls, so
TEXT that it cannot come out again.
TEXT Then the way out opens.

PAGE boss1 none
TITLE Pounce
TEXT In here FIRE is a pounce.
TEXT Jump on the guard, and he is out
TEXT for three seconds.
TEXT
TEXT A wall leaves Level Seven dazed.
TEXT Jump on it then: one more hit.
TEXT
TEXT Never jump on it while it is awake.

PAGE free1 free
TITLE Exec is free
TEXT "Where was I? You. Now you. Next!"
TEXT
TEXT Four core components still wait.
TEXT The next Core is open.

PAGE free1 note
TITLE A note under the clock
TEXT If you can read this, it boots.
TEXT
TEXT Do not thank me. I only gave them
TEXT names, and hoped they would share.
TEXT
TEXT - C

PAGE core2 none
TITLE The PPC Core
TEXT They call it the Mirror.
TEXT
TEXT Here the road split in two.
TEXT Both ways went on,
TEXT and both are still alive.
TEXT
TEXT Here you can go two ways as well.

PAGE core2 core
TITLE Free Intuition
TEXT It sees every screen but itself.
TEXT Rooms to get through: {rooms}

PAGE free2 free
TITLE Intuition is free
TEXT "I cannot see you. I knew you came."
TEXT
TEXT Three core components still wait.
TEXT The next Core is open.

PAGE free2 note
TITLE A note behind the mirror
TEXT There were two roads. I could not
TEXT choose, so I kept both copies.
TEXT
TEXT That was the day I learned
TEXT to write down what I had changed.
TEXT
TEXT - C

PAGE core3 none
TITLE The x86 Core
TEXT They call it the Foundry.
TEXT
TEXT Its machines are too big for one.
TEXT The work is shared out,
TEXT and nobody goes on
TEXT until everybody is there.

PAGE core3 core
TITLE Free Graphics
TEXT It draws all you see. It knows that.
TEXT Rooms to get through: {rooms}

PAGE free3 free
TITLE Graphics is free
TEXT "Frozen? I hope it was my good side."
TEXT
TEXT Two core components still wait.
TEXT The next Core is open.

PAGE free3 note
TITLE A note on a machine
TEXT It was late. It worked once,
TEXT so I went to bed.
TEXT
TEXT If it stops when two of them run
TEXT at the same time, that is on me.
TEXT
TEXT - C

PAGE core4 none
TITLE The ARM Core
TEXT They call it the Garden.
TEXT
TEXT It is quiet here.
TEXT Some doors have only one key.
TEXT Take it, use it, give it back.
TEXT
TEXT Two who each keep one,
TEXT and want the other, stay for ever.

PAGE core4 core
TITLE Free DOS
TEXT It keeps the disks, all of them.
TEXT Rooms to get through: {rooms}

PAGE free4 free
TITLE DOS is free
TEXT "Returned on time. How rare."
TEXT
TEXT Only Layers still waits.
TEXT The way to the Heart is open.

PAGE free4 note
TITLE A note in the grass
TEXT I left a line in here for myself:
TEXT
TEXT /* fix before anyone sees this */
TEXT
TEXT Then I forgot where I put it.
TEXT So you are the first to see it.
TEXT
TEXT - C

PAGE core5 none
TITLE The SMP Heart
TEXT All the Cores beat here together.
TEXT
TEXT Its gates let a few in, and count.
TEXT When it is full you wait
TEXT until somebody leaves.
TEXT
TEXT Layers is here, the last of the five.
TEXT And so is Deadlock.

PAGE core5 note
TITLE The last note
TEXT I can see you. I cannot reach in.
TEXT
TEXT From out here I can only stop it
TEXT all, and start it again.
TEXT
TEXT You are inside. You can do better.
TEXT
TEXT - C

PAGE core5 core
TITLE Free Layers
TEXT It keeps the windows whole.
TEXT Rooms to get through: {rooms}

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
TEXT One disk rolled
TEXT into the 68k Core,
TEXT near the end of it.
TEXT
TEXT Bring it, and I
TEXT will start it."

PAGE disk1 fred
TITLE You found it!
TEXT "Number 1121!
TEXT Boing! What a ball.
TEXT Hit my ten lost
TEXT floppies with it.
TEXT Arrows push it,
TEXT FIRE kicks it up.
TEXT
TEXT Come back for it
TEXT when you like."
