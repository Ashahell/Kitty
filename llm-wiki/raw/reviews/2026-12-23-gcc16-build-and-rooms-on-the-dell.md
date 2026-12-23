# The gcc 16.2.0 build and the playable rooms on the Dell E6320

> Source: spike-server runs on the Dell (agent `e6320`, session 12) in the Kitty session; logs and pictures in build/m3y-dell/ (not in git)
> Collected: 2026-12-23
> Published: 2026-12-23

On 2026-12-23, on the owner's request ("Run on the Dell"), a fresh build of `ffa766c` with gcc 16.2.0
ran on the Dell from `RAM:m3y`. All 12 programs passed aros_lint (0 ERR, 0 WARN) first. This is the
first run of a gcc 16 Kitty build on AROS, and the first run of the rooms there.

## Test suites and replays

Ten suites, each rc=0 with `fails=0`: t-flowfield 93, t-hub 119, t-input 60, t-level 234, t-look 1058,
t-save 182, t-seq 132, t-session 108, t-sim 143, t-snapshot 44 checks. All 24 replays MATCH their Linux
hash; the flipped-bit log MISMATCHes (rc=1), as it must. `CENSUS h7 pass=102 fails=0 blocked=2`; the two
BLOCKED lines are the STAMP lines. The whole script took about 1 second.

## Engine, headless

`--headless` under `Stack 1048576`, `VK_DRIVER` unset; every run answered
`tier=lavapipe device="llvmpipe (LLVM 20.1.0, 256 bits)"`, rc=0, `validation_messages=0`.

| Run | Frames | elapsed_us | End of the room | Pictures against Linux |
|---|---|---|---|---|
| default look | 300 | 12986259 | - | 71 of 81920 pixels differ, in each of 3 |
| L4 look | 300 | 15085044 | - | 221, 221 and 223 of 327680 pixels differ |
| r01_corridor | 41 | 237575 | `win=1 lose=0 hash=e6711bc6e9380948` | 2 of 2 identical |
| r22_fork_puzzle | 155 | 329994 | `win=1 lose=0 hash=e7e88b40b66223b0` | 4 of 4 identical |
| r26_clone_lock | 127 | 302653 | `win=1 lose=0 hash=30552caba3ba59da` | 4 of 4 identical |

The three room hashes equal Linux. The r22 and r26 pictures include ticks while a clone is recorded.

## Engine, in a window, with injected keys

Raw keys sent by the lane's `--ui-rawkey`, not typed on the keyboard. `surface=ok`, 320x256,
`present_mode=IMMEDIATE`, rc=0 and `validation_messages=0` on every run.

- r01_corridor, 20 s: won by holding right, R started it again (`room_retry n=1`), won again:
  `room_end ticks=69 win=1 lose=0`. 973 frames, `catchup_dropped=27`.
- r21_fork_intro, 20 s and 24 s: a clone recording was started and R left it (`room_retry n=1`, Kitty at
  the start again). The screenshot shows the red recording border and the clone's marker; the clone was
  already against the wall, so no movement is seen in it. 1173 frames in 24 s, `catchup_dropped=27`.
  r21 was not won live on the Dell.

## Lane notes

- `--put-tree` needs `tar` on the guest; the Dell has none ("tar: object not found") and the submit still
  says PASS. Files were sent one by one: 279 of 279 with `sha_ok=True`, in about 55 seconds.
- Another session rebooted the Dell in the middle of the first transfer. Agree on the Dell with the other
  session (SendMessage) before a run.
- `--ui-capture` refuses scale 1 on this screen; scale 2 works (683x384, about 4 seconds).

## Not tested

The physical keyboard, r21 won live, the Vulkan4AROS driver (`v4a`), and the six rooms that keys cannot win.
