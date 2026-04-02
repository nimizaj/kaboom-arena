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
- keep at least one safe path from left to right in both phases
- avoid phase edits that instantly trap the player with no recovery route

Gameplay behaviour
- one chunk is active at a time in the current implementation
- phase A starts first
- the chunk swaps between phase A and phase B every 15 seconds
- both phase files should therefore be treated as live gameplay states, not just authoring variants

Workflow
1. Duplicate an existing chunk phase pair.
2. Rename both files to a new chunk number.
3. Edit the ROWS block with only 0 and 1.
4. Set ENTRY_ROW, EXIT_ROW, and SPAWN_ROW.
5. Run the game and confirm the hamster can traverse both phases safely.
6. Wait for the 15 second phase swap and verify the player is not placed into an unavoidable death state.
