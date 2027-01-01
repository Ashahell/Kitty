# The storyline, draft 2 (for the owner to review)

> Source: Kitty Claude Code session, 2026-12-26, after the owner's comments on [draft 1](2026-12-26-storyline-draft-1.md) ([decisions](../project/2026-12-26-story-chapters-and-minigames.md))
> Collected: 2026-12-26
> Published: 2026-12-26

A proposal. Since 2026-12-27 its names and texts for Chapters 1 to 5 are in the game ([M6a](../reviews/2026-12-27-m6a-names-and-pages-of-draft-2.md)). It replaces draft 1. The rule for it: **the story is made up, the facts are not.**
Section 8 lists the facts with where they were checked, and what is not checked yet.

## 1. The story in short

Kathy is a small task in RAM. She has the lowest priority of all, so there was always somebody more important, and she never got a turn.
She slept through her whole life.

Then everybody more important starts to wait for somebody else, in a ring. For the first time nobody is before her. She wakes up,
because she is the only one left who can run.

Outside, C sees that nothing moves. In the morning he will switch the machine off and on. What is in RAM is gone then: her home, everybody
in it, herself, and a file with only a name, Kitty.

## 2. Who Kathy is

- **A task.** Exec gives each task its turn, the highest priority first. Hers is the lowest. She lives in RAM and works in the CPU,
  like every task: RAM is home, the CPU is where you are when it is your turn.
- **A game.** She is the first thing C ever made on this machine: a cat that chases the pointer. A toy, so he gave it the lowest priority.
  That is why she jumps and plays, and why nobody took her seriously.
- **In the end, a process.** On this system a process is a task that DOS knows; only a process can work with files. She becomes one in
  Chapter 5, and it matters: before that she can save nobody.

**Her purpose** grows. First she only wants to know why it is so quiet. Then she wants her neighbours back. At last she has to get
everybody out before the morning.

**What she can lose:** everything in RAM. Her neighbours, who have only just learned her name. Herself. And Kitty, who is not written yet.

**Her weakness is her strength.** The important ones are stuck because they hold important things. She holds nothing.

## 3. The others

- **Deadlock.** A voice with good advice: "Hold on to what you have. If nobody lets go, nobody loses anything." It is afraid of the
  morning too, and believes it saves everyone by keeping them still.
- **C.** Outside. He reads what the machine writes to its debug line, and can't reach in. His notes hint, more each time, that Deadlock is
  his own mistake: two locks, taken in the wrong order. The story never says it.
- **Frederick** keeps the floppies. A floppy keeps what is on it when the power goes.
- **The Archivist** writes only in the heads of README files: one line for each chapter, which together solve the ending.
- **The five core components:** Exec counts; Intuition sees everybody but itself; Graphics is vain; Layers is patient and always behind
  somebody; DOS is strict, speaks a little old-fashioned, and comes from Cambridge.

## 4. The eight chapters

The order is the owner's: her home first, then Exec, then Intuition, and on. The five components take Chapters 1 to 5. The PPC no longer
has anything to do with Intuition. The processors get a chapter of their own, where they belong.

**Not every chapter is rooms.** Each one has its own way of playing, taken from what the component really does:

| Ch | Where | Puts right | You play |
|---|---|---|---|
| 1 | RAM: and the CPU | Exec | walking through RAM:, and rooms in the CPU |
| 2 | The Screens | Intuition | sliding screens and windows to make a way |
| 3 | The Beam | Graphics | a scrolling run ahead of the beam |
| 4 | Behind the Windows | Layers | hiding and finding on several layers |
| 5 | The Drawers | DOS | exploring one big map, with a Shell |
| 6 | The Crossroads | the ways apart | two worlds next to each other |
| 7 | Many Cores | the locks | several Kathys at the same time |
| 8 | The Morning | everybody | bringing them all to safety |

### Chapter 1. RAM: and the CPU: Exec

**Start.** Kathy wakes at home in RAM:. The neighbours stand still in the street, in the middle of a word. A sign on every door: *waiting*.
You walk round, look, and find that nobody can hear you. The only light is on in the CPU.

**Getting Exec to work again**, in four parts. Each is one thing Exec does, and after each one you see the town react:
1. **The turn.** Tasks get the CPU in order of priority. She learns to stop the others for a moment (Forbid).
2. **The signal.** A task sleeps until somebody signals it. She learns to wake a neighbour.
3. **The message.** Tasks leave messages at each other's port. She learns to ask for something and go on.
4. **The memory.** Exec hands out memory and wants it back. She learns to give back what she doesn't need.

The twelve rooms we have are the first part and the way to the boss; they can be spread over the four parts.
- *Boss:* Level Seven, the interrupt that nothing can mask. It is why Forbid does not help. She digs through memory to get away from it (5.2).
- *Exec wakes:* "Next! ... Who are you? You are at the very bottom of my list." It is not meant unkindly. It is simply true.
- *Deadlock:* "How quiet it is. Nobody is late now."
- *C:* "If you can read this, it boots."

### Chapter 2. The Screens: Intuition

Exec can give turns again, but nobody hears the mouse or the keys, and the windows stand still. Intuition is responsible for that.
**Play:** every screen is a place, and you can slide it down to see the one behind it. A window can be moved, sized or brought to the
front; what is in it moves along. You make bridges and ways out of windows.
- *Boss, The Pointer.* The mouse pointer has gone wild. Kathy was made to chase it. It is the first time she plays her own game, and she
  begins to suspect what she is.
- *Intuition wakes:* "I see you. I never noticed you before." It can arrange everything again, but it opens its eyes on a black screen: it
  needs Graphics to draw, and Layers to keep the windows apart.
- *Deadlock:* "They all look at you now. How long will that last?"

### Chapter 3. The Beam: Graphics

The picture on a screen is drawn by a beam, line by line, from top to bottom, many times a second. The Copper follows it and changes the
colours on the way. The blitter moves pieces of picture, one job at a time, and everybody wants it.
**Play:** a world that scrolls, with the beam behind you. Colours are layers of the world: take one away, and its walls are gone.
- *Boss:* Graphics' own masterpiece, that never wants to be finished.
- *Graphics wakes* and is insulted by how the town looks. It paints it anew.
- *C:* "It was late. It worked once, so I went to bed."

### Chapter 4. Behind the Windows: Layers

Where windows overlap, somebody has to remember what is behind them. That is Layers. Nobody ever thanks it.
**Play:** one place in several layers. You hide behind what is in front, and look for what was covered up and forgotten.
- *What she finds there:* C's first program, under everything else. It is she. "Only a toy. Lowest priority. I could not throw it away."
- **She makes the mistake.** Deadlock: "Hold on to this one. Only until you have the next." She keeps a layer locked and reaches for
  Intuition. It is exactly the wrong order, and the real system warns against it in so many words. The town freezes again. This time she did it.
- *Boss:* the small ones are stuck between the layers, and she has to get them out.
- *Layers wakes:* "It happens to everybody once. Let go of mine first." It is the one who forgives.

### Chapter 5. The Drawers: DOS

DOS is older than the rest and came from somewhere else. It keeps drawers in drawers in drawers, and answers only if you ask it properly.
**Play:** one large map to explore freely, with a Shell in which a few real commands work: `cd`, `list`, `assign`. You find keys, notes,
people and shortcuts in the order you like.
- *She becomes a process.* DOS gives her a number. Now she can open a file, and there is Kitty: a name, and nothing else.
- *Boss:* a disk that spins and won't stop.
- *The setback:* she wants to save everybody to the disk. **"Volume is write protected."** The tab on the floppy is outside, and only C
  can move it.
- *DOS:* "There is one other place. It is not large."

All five work. The town celebrates. Then somebody stops in the middle of a dance.

### Chapter 6. The Crossroads

The freeze comes from somewhere none of the five knows: from the newer part of the machine. The road there is the history of the family.
In 1997 there were boards with two different processors, the old one and a PowerPC, that shared one memory. Later the ways parted, and
all of them still go on. AROS itself went onto many kinds of processors.
**Play:** two worlds next to each other. What you do in one has an effect in the other, and both have to arrive before you can go on.
- *The tone:* a tribute. No way is the wrong one, and nobody is the villain.
- *What she learns:* she does not belong to one machine. The same Kathy can live on another.
- *C:* "There were two roads. I could not choose, so I kept both copies."

### Chapter 7. Many Cores

The new part has many Cores that really work at the same time. **Here her first trick fails:** Forbid only stops the Core she is on; the
others go on. She needs what the important ones use: locks, and an order to take them in.
**Play:** several Kathys at once, on several Cores, who need the same few things.
- *Here Deadlock was born:* two locks, two Cores, and a line with a note: "fix before anyone sees this".
- *Deadlock:* "I never hurt anybody. I only kept them."
- *C:* "It is getting light here."

### Chapter 8. The Morning

There is one place in memory that stays when the machine is restarted with the keys: **RAD:**. It is lost only when the power goes. It is
as large as one floppy.
1. *She tries it alone*, with ever more of herself. It gets worse (as now: the swarm).
2. *Everybody helps.* Each holds one thing, in order, by the Archivist's lines. The ring opens (as now: the last room).
3. *Out of RAM:.* The town moves into RAD:. It is too small for everything, and the player decides what comes along: things, memories, the
   square. Not people: they all fit, if everybody leaves something behind. The last place she gives to Kitty.
4. *Boss, The Ring:* Deadlock itself. In every round you win by letting go.
5. *One line for C.* His hand is on the switch, and with the power RAD: goes too. She writes to the debug line: "Still here. Use the keys. - K".
6. *A moment of nothing.* Then the restart, with the keys. The town comes back, a little different: what you brought is there, what you
   left is not.
7. *Exec calls the first name.* It is hers. She lets somebody else go first: Kitty.
8. *The credits*, and one line from C: "Good morning."

## 5. Minigames

(Reworked on 2026-12-26 after the owner's comments.) We borrow the kind of game, never a name, a level or a picture. The games named are examples.

### 5.1 The boss games

Each has two forms. **As a boss fight** it is one stage of two to four minutes. **From the floppy** it is a full game: about 25 levels in five
worlds, each world with something new, a boss at the end of each, saved progress and a high score.

| Ch | Game | Kind | What you do |
|---|---|---|---|
| 1 | **Level Seven** | digging, *Boulder Dash* | see 5.2 |
| 2 | **The Pointer** | duel, *International Karate +* (1988) | jumps, feints and timing against the wild mouse pointer |
| 3 | **Copper Run** | shooter, *Xenon 2* (1989) | fly ahead of the beam; the colours change by the line |
| 4 | **Marchers** | crowd puzzle, *Lemmings* (1991) | give the small ones jobs and dig them home through the layers |
| 5 | **Eighty Tracks** | racer, *Super Cars II* (1991) | race on a spinning floppy, from the outer track to the inner one |
| 6 | **Two Boards** | pinball, *Pinball Dreams* (1992) | see 5.3 |
| 7 | **Rush Hour** | roads and carriers, *The Settlers* (1993) | lay crossings so that nobody waits in a ring |
| 8 | **The Ring** | all of them | a short round of each, won by letting go |

### 5.2 Level Seven becomes a digging game

The owner is right: the fight we have is dropping walls from doors, not digging. The new one:
- Kathy digs her way through a field of **memory**. Where she has been, it is empty.
- Loose **blocks** lie in it. Take away what is under one and it falls, rolls off others, and crushes what is below: a guard, the boss, or her.
- She collects **free bytes**. With enough of them the way out opens.
- **Level Seven** hunts her through the tunnels she dug herself. It can't dig, so every tunnel is also a way for it. Three blocks on its head
  and it is gone; or lock it in behind fallen blocks. Both ways to win stay.
- Going back in time and the nine lives work as they do now.
- **The five worlds** from the floppy: digging; blocks that roll; things that change when they fall; memory that grows and must be shut in; all together.

It works in whole cells, like our rooms, so it can use what we have, and the solver can check the levels. The present fight stays in the game until the new one is
fun to play, and then goes. The green x and the doors go with it; the pounce can stay.

### 5.3 Two Boards: Frederick helps a little

It is one game for one player. There are two tables next to each other, one for each processor. **You play the left one. Frederick plays the right one.**
- When the ball goes over to him, he keeps it in play for a while and shoots it back. He is keen and a bit clumsy: he never scores much, and he never loses your ball.
- What he hits decides what waits for you on your table. You can ask him for one thing: "keep it" or "send it back".
- In the story he comes because one processor can't do it alone, which is what the chapter is about. It is the only time he leaves his quay.

### 5.4 Fast RAM: Kathy on a skateboard

A fast side-scrolling game, asked for by the owner: the skateboard and the hurry of *Wonder Boy*, the speed and slopes of *Sonic*.
The name is a real thing in an Amiga: Fast RAM is the memory that the processor has to itself.
- **The board never stands still.** You steer how fast, you jump, you duck. Slopes give speed, loops and walls ask for it.
- **Energy runs out** all the time; what you pick up on the way fills it. So you can't dawdle.
- **One hit and the board is gone.** You go on, on foot and slower, until you find another. The next hit costs the life.
- **Two or three ways through each level:** the high one is fast and hard, the low one safe and slow, and some are hidden.
- **Eight worlds, one for each chapter's place**, of three levels and a chase. A new world opens when a chapter is finished, so it grows with the story.

It is the biggest of all the games, and not a boss: **it comes from Frederick** (5.6).

### 5.5 Hidden floppies

One lies off the way in each chapter. These are smaller: five to ten levels, or one endless game for a high score.

| Ch | Floppy | Kind |
|---|---|---|
| 1 | **Boing!** (exists) | the ball that kicks floppies |
| 2 | **Event Line** | lay pipes before the signal comes, *Pipe Mania* (1989) |
| 3 | **Raster Climb** | climb on coloured arches, *Rainbow Islands* (1989) |
| 4 | **Gravity Marble** (already in the design) | a marble on slopes, *Marble Madness* (1986) |
| 5 | **Boot Block** | take over machines, deck by deck, *Paradroid 90* (1990) |
| 6 | **Bit Breaker** | breaking bricks, *Arkanoid* |
| 7 | **Bus Error** | a rough ball sport, *Speedball 2* (1990) |
| 8 | **The Fish** (already in the design) | an empty dock, a chair and a line in the water. No points, no hurry |

## 6. Frederick: what you get from him, and for what

- **He starts a floppy** you bring. Free.
- **The next era** for a game, up to 2026. Costs cycles; each step adds something to the play, not only to the picture.
- **The skateboard.** Bring him three hidden floppies and he looks under his box: "I never learned it." With it Kathy can ride through the
  village, and Fast RAM starts from its floppy.
- **Extra levels:** a second, harder set for a boss game. Costs cycles.
- **Boards:** other skateboards, each with its own feel: faster, higher, steadier. Costs cycles.

**Cycles** are processor time to spare. Each source pays once: a fast room or stage, a sleeping neighbour woken off the way, a good score, a world of a
minigame finished. Never real money. Playing only the story pays for about a third. Kathy had the lowest priority and never got a cycle; now she
earns them, and gives them away.

### What that means for the work

Seventeen games is a lot, and nine of them are long. So:
1. **A rough version first** of each, playable in a few minutes. The owner says if it is fun. Only then levels and looks.
2. **Order:** Level Seven as a digging game first, because it can use what we have; then Fast RAM, which needs the most new things.
3. **Shared parts:** one way to save, score, choose levels and draw each era, for all games.
4. **Long games come in two steps:** first the boss fight and one world, the other worlds after the story is complete.
5. The upgrade steps go by the chapter a game starts in, as in draft 1. The small ones get one step only: to 2026. Boing! too.

## 7. What changes in the game that exists

- **The opening:** she does not sleep in swap space, and she is not "the first process".
- **Chapter 2's text** loses the PPC. Its three rooms move to Chapter 6; that is where two ways belong.
- **The clones** are a second task that runs the same code, not a fork.
- **DOS and Layers change places** in the order.
- **The boss of Chapter 1** becomes a digging game (5.2).
- **Kept:** Chapter 1's other rooms, the village (it becomes her home in RAM:), Frederick, C's notes, the looks, the swarm, the last room, the restart, the credits.
- **New ways of playing** are the most work: Chapters 2, 3, 4 and 5 each need rules of their own. Chapter 2's windows were already planned in the design.

## 8. The facts

| Fact in the story | Where it was checked |
|---|---|
| Exec by Carl Sassenrath, Intuition by RJ Mical, graphics by Dale Luck; the Amiga came out in July 1985 | web search: Wikipedia, IEEE Spectrum |
| AmigaDOS came from TRIPOS, from Cambridge, through MetaComCo | web search: generationamiga.com |
| Intuition is from 1985 on the 68000; the PowerPC boards of phase5 came in 1997. They have nothing to do with each other | web search: Wikipedia, PowerUP |
| A phase5 board had a 68k and a PowerPC processor, and programs for both ran side by side | the same |
| MorphOS 0.1 August 2000; AmigaOS 4 first in April 2004; both still run well-behaved 68k programs | Wikipedia |
| AROS began in 1995 and has code for 68k, x86, PowerPC, ARM and RISC-V | AROS source, `arch/`; Wikipedia |
| Intuition opens Graphics and Layers when it starts | AROS `rom/intuition/intuition_init.c:146-149` |
| Real order of starting: Exec, Graphics, Layers, Intuition, DOS last | `residentpri` 65, 64, 15, -120 in the `.conf` files |
| Forbid() stops the other tasks, and with many Cores only on the Core that calls it | `rom/exec/forbid.c` |
| Never lock Intuition while you hold a layer | `LockIBase()` in AROS, NOTES |
| Taking several semaphores in a different order can deadlock | `rom/exec/obtainsemaphorelist.c` |
| Work on several Cores in AROS began in 2017, on 64-bit x86 | web search |
| RAD: survives a restart, RAM: does not; by default about 880 K | web search: Amiga documentation of the 1990s |
| The level 7 interrupt can't be masked on the 68000 | AROS `arch/m68k-amiga/kernel/amiga_irq.c:300` ("NMI - no way around it") |
| Boing Ball: January 1984, RJ Mical and Dale Luck. That it was made in one night is a legend | web search |
| The Fish disks ran from 1986 to 1994 | Wikipedia |

**From my own knowledge, to be checked before it goes into the game:** a task that is not a process can't use files; the scheduling by priority in
detail; the Copper and the blitter; 80 tracks on a floppy; the debug line; the number of the last Fish disk (1120 according to a link title, which fits our Boing! as 1121).
The Amiga years of *Boulder Dash* and *Arkanoid* are not confirmed; *Wonder Boy* and *Sonic* are
named by the owner as examples and were not looked up. Fast RAM as the processor's own memory also is to be checked.

**Where the story departs from the facts on purpose:**
- RAD: survives a restart on the Amiga. AROS has a `ramdrive.device`, but its source shows nothing that keeps the contents over a restart,
  so on AROS it probably does not. The story follows the Amiga here.
- The components are persons. In reality they are libraries, not tasks, and can't wait themselves; the tasks that use them can.
- If Exec really stood still, Kathy would not run either. In the story it can do one last thing: give the turn to whoever is ready.
- The player frees Intuition before Graphics and Layers, though the machine starts them the other way round. The story uses it: Intuition wakes and sees nothing.
- One machine that holds the whole history from 1985 until today does not exist.

## 9. For the owner to decide

1. Kathy as the task with the lowest priority, who can only run because all others wait?
2. The ways of playing in the table of section 4: all of them, or fewer?
3. The minigames of section 5, as they are now?
4. The mistake in Chapter 4, which the player can't prevent?
