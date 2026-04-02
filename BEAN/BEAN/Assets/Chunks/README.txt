Kaboom Arena Chunk Format

Each chunk is stored as a plain text file.

Required fields
NAME
WIDTH
HEIGHT
ENTRY_ROW
EXIT_ROW
SPAWN_ROW
ROWS
END

Tile meaning
1 = solid platform tile
0 = empty space

Rules
- width must always be 24
- all rows must be exactly 24 characters
- height must match the number of rows under ROWS
- every chunk should have both a phase_a and phase_b version
- phase A and phase B should describe the same traversal idea with alternate safe routes
- do not create impossible jumps wider than the hamster can cross
- keep at least one safe path from left to right
- avoid phase edits that instantly trap the player with no recovery route

Workflow
1. Duplicate an existing chunk phase pair.
2. Rename both files to a new chunk number.
3. Edit the ROWS block with only 0 and 1.
4. Set ENTRY_ROW, EXIT_ROW, and SPAWN_ROW.
5. Run the game and confirm the hamster can traverse the platforms.

Current commit 9 behaviour
- the game loads chunk_01 and chunk_02 phase pairs from Assets/Chunks
- one chunk is selected for the run at init time
- phase A is active for now
- commit 10 will add the time-based A/B phase switching rule
