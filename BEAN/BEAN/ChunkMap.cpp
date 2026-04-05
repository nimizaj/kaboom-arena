//Yun Xi, Yuan Ning
#include "ChunkMap.hpp"
#include "Player.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

extern Player hamster;

// Internal State
namespace
{
    // Data Structures

    // A blueprint loaded from a text file
    struct ChunkDefinition
    {
        char name[64];
        int width;
        int height;
        int entryRow;
        int exitRow;
        int spawnRow;
        std::vector<std::string> phaseARows;
        std::vector<std::string> phaseBRows;
    };

    // A physical manifestation of a chunk currently loaded in the world
    struct ChunkInstance
    {
        int chunkIndex;
        float centerX;
    };

    enum PhaseRuntimeState
    {
        PHASE_STATE_STABLE = 0,
        PHASE_STATE_WARNING,
        PHASE_STATE_TRANSITION
    };

    // Used to smoothly slide a platform from Phase A's layout to Phase B's layout
    struct AnimatedPlatform
    {
        Platform startPlatform;
        Platform endPlatform;
        bool hasStart;
        bool hasEnd;
    };

    // Global Rendering & State Variables

    static AEGfxVertexList* pMeshPlatform = nullptr;
    static AEGfxTexture* pTexPlatform = nullptr;

    static std::vector<ChunkDefinition> gChunkLibrary;

    // We keep a sliding window of exactly 3 chunks (Previous, Current, Next)
    // to create the illusion of an endless corridor.
    static std::vector<ChunkInstance> gChunkWindow;

    // Current active physical world
    static std::vector<Platform> gActivePlatforms;
    static std::vector<AABB> gCollisionRects;
    static std::vector<AEVec2> gPickupAnchors;
    static std::vector<float> gHazardColumns;

    // The world layout we are transitioning *into*
    static std::vector<Platform> gTargetPlatforms;
    static std::vector<AABB> gTargetCollisionRects;
    static std::vector<AEVec2> gTargetPickupAnchors;
    static std::vector<float> gTargetHazardColumns;

    static std::vector<AnimatedPlatform> gAnimatedPlatforms;
    static std::vector<int> gWarningFlashSourceIndices;
    static std::vector<Platform> gWarningGhostPlatforms;

    static bool gIsPhaseA = true;
    static PhaseRuntimeState gPhaseState = PHASE_STATE_STABLE;
    static float gPhaseTimer = 0.0f;
    static float gWarningTimer = 0.0f;
    static float gTransitionTimer = 0.0f;

    // Constants & Tuning Variables

    static const int CHUNK_WIDTH = 24;
    static const int CHUNK_HEIGHT = 12;
    static const float TILE_WIDTH = 64.0f;
    static const float TILE_HEIGHT = 60.0f;
    static const float CHUNK_WORLD_WIDTH = CHUNK_WIDTH * TILE_WIDTH;
    static const float CHUNK_LEFT_X = -768.0f;
    static const float CHUNK_TOP_Y = 240.0f;

    static const float PLAYER_SPAWN_OFFSET_Y = 65.0f;
    static const float PICKUP_SPAWN_OFFSET_Y = 45.0f;

    // Phase swapping timers
    static const float PHASE_CYCLE_DURATION = 15.0f;
    static const float WARNING_DURATION = 2.0f;
    static const float TRANSITION_DURATION = 0.75f;

    // Prevents the generator from putting the entry to the next chunk too far down
    static const int MAX_FORWARD_DROP_ROWS = 6;
    static const float WARNING_FLASH_SPEED = 10.0f;

    // "Floor-is-Lava" mechanic tuning
    static const float PLATFORM_STAND_LIMIT = 0.95f;
    static const int PLATFORM_BLINK_COUNT = 3;
    static const float PLATFORM_BLINK_INTERVAL = 0.12f;
    static const float PLATFORM_WARNING_WINDOW = PLATFORM_BLINK_COUNT * PLATFORM_BLINK_INTERVAL;
    static const float PLATFORM_RESPAWN_TIME = 2.2f;
    static const float PLATFORM_STAND_EPSILON_Y = 10.0f;

    // Helper Math & Logic

    static int ClampRow(int row)
    {
        if (row < 0) return 0;
        if (row > CHUNK_HEIGHT - 1) return CHUNK_HEIGHT - 1;
        return row;
    }

    static float TileCenterX(float chunkCenterX, int column)
    {
        return chunkCenterX + CHUNK_LEFT_X + ((float)column * TILE_WIDTH) + (TILE_WIDTH * 0.5f);
    }

    static float TileCenterY(int row)
    {
        return CHUNK_TOP_Y - ((float)row * TILE_HEIGHT) - (TILE_HEIGHT * 0.5f);
    }

    static float GetStableDuration()
    {
        float stableDuration = PHASE_CYCLE_DURATION - WARNING_DURATION - TRANSITION_DURATION;
        if (stableDuration < 0.1f) {
            stableDuration = 0.1f;
        }
        return stableDuration;
    }

    static std::string Trim(const std::string& input)
    {
        const size_t start = input.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return std::string();
        const size_t end = input.find_last_not_of(" \t\r\n");
        return input.substr(start, (end - start) + 1);
    }

    static bool NearlyEqual(float a, float b, float epsilon)
    {
        return std::fabs(a - b) <= epsilon;
    }

    static void ClearPhaseTransitionData()
    {
        gTargetPlatforms.clear();
        gTargetCollisionRects.clear();
        gTargetPickupAnchors.clear();
        gTargetHazardColumns.clear();
        gAnimatedPlatforms.clear();
        gWarningFlashSourceIndices.clear();
        gWarningGhostPlatforms.clear();
        gWarningTimer = 0.0f;
        gTransitionTimer = 0.0f;
    }

    static void RebuildCollisionRectsFromActivePlatforms()
    {
        gCollisionRects.clear();
        for (size_t i = 0; i < gActivePlatforms.size(); ++i) {
            const Platform& platform = gActivePlatforms[i];

            // Don't build hitboxes for collapsed platforms
            if (platform.Current_State == 0 || platform.isCollapsed) continue;

            AABB bounds;
            bounds.min.x = platform.position.x - (platform.scale.x * 0.5f);
            bounds.max.x = platform.position.x + (platform.scale.x * 0.5f);
            bounds.min.y = platform.position.y - (platform.scale.y * 0.5f);
            bounds.max.y = platform.position.y + (platform.scale.y * 0.5f);
            gCollisionRects.push_back(bounds);
        }
    }

    // File Parsing Logic

    static bool ParseChunkFile(
        const char* filePath,
        char* outName,
        int* outWidth,
        int* outHeight,
        int* outEntryRow,
        int* outExitRow,
        int* outSpawnRow,
        std::vector<std::string>& outRows)
    {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::printf("WARNING: Failed to open chunk file: %s\n", filePath);
            return false;
        }

        std::string line;
        bool readingRows = false;
        outRows.clear();

        while (std::getline(file, line)) {
            line = Trim(line);
            if (line.empty()) continue;

            if (readingRows) {
                if (line == "END") break;
                outRows.push_back(line);
                continue;
            }

            std::istringstream stream(line);
            std::string key;
            stream >> key;

            if (key == "NAME") {
                std::string value;
                stream >> value;
                strncpy_s(outName, 64, value.c_str(), _TRUNCATE);
            }
            else if (key == "WIDTH")      stream >> *outWidth;
            else if (key == "HEIGHT")     stream >> *outHeight;
            else if (key == "ENTRY_ROW")  stream >> *outEntryRow;
            else if (key == "EXIT_ROW")   stream >> *outExitRow;
            else if (key == "SPAWN_ROW")  stream >> *outSpawnRow;
            else if (key == "ROWS")       readingRows = true;
        }

        // Data Validation
        if (*outWidth != CHUNK_WIDTH || *outHeight != CHUNK_HEIGHT) {
            std::printf("WARNING: Chunk file %s has invalid size metadata. Expected %dx%d.\n", filePath, CHUNK_WIDTH, CHUNK_HEIGHT);
            return false;
        }

        if ((int)outRows.size() != CHUNK_HEIGHT) {
            std::printf("WARNING: Chunk file %s has %d rows. Expected %d.\n", filePath, (int)outRows.size(), CHUNK_HEIGHT);
            return false;
        }

        for (int row = 0; row < CHUNK_HEIGHT; ++row) {
            if ((int)outRows[row].size() != CHUNK_WIDTH) {
                std::printf("WARNING: Chunk file %s row %d has invalid width.\n", filePath, row);
                return false;
            }
            for (int col = 0; col < CHUNK_WIDTH; ++col) {
                if (outRows[row][col] != '0' && outRows[row][col] != '1') {
                    std::printf("WARNING: Chunk file %s row %d contains invalid character.\n", filePath, row);
                    return false;
                }
            }
        }
        return true;
    }

    // Harcoded chunks in case the text files fail to load or are missing
    static void AddFallbackChunk(const char* name, int entryRow, int exitRow, int spawnRow, const char* const* phaseARows, const char* const* phaseBRows)
    {
        ChunkDefinition chunk{};
        std::memset(chunk.name, 0, sizeof(chunk.name));
        strncpy_s(chunk.name, sizeof(chunk.name), name, _TRUNCATE);
        chunk.width = CHUNK_WIDTH;
        chunk.height = CHUNK_HEIGHT;
        chunk.entryRow = entryRow;
        chunk.exitRow = exitRow;
        chunk.spawnRow = spawnRow;

        for (int i = 0; i < CHUNK_HEIGHT; ++i) {
            chunk.phaseARows.push_back(phaseARows[i]);
            chunk.phaseBRows.push_back(phaseBRows[i]);
        }
        gChunkLibrary.push_back(chunk);
    }

    static void BuildFallbackChunkLibrary()
    {
        static const char* chunk01A[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000111",
            "000000000000000011100000",
            "000000000001110000000000",
            "000000001110000000000000",
            "000011100000000111000000",
            "000000000000000000000000",
            "111000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000"
        };
        static const char* chunk01B[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000111000",
            "000000000000111000000000",
            "000000111000000000000000",
            "000000000000000111000000",
            "000111000000111000000000",
            "000000000000000000000000",
            "111000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000"
        };
        static const char* chunk02A[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000111",
            "000000000000000000111000",
            "000000000000000111000000",
            "000000000111000000000000",
            "000001110000000000000000",
            "000000000000000000000000",
            "111000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000"
        };
        static const char* chunk02B[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000111",
            "000000000000000111000000",
            "000000000111000000000000",
            "000000000000111000000000",
            "000111000000000111000000",
            "000000111000000000000000",
            "111000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000"
        };

        AddFallbackChunk("chunk_01", 9, 3, 9, chunk01A, chunk01B);
        AddFallbackChunk("chunk_02", 9, 3, 9, chunk02A, chunk02B);
    }

    static void LoadChunkLibraryFromFiles()
    {
        struct ChunkFilePair {
            const char* baseName;
            const char* phaseAPath;
            const char* phaseBPath;
        };

        static const ChunkFilePair chunkFiles[] = {
            { "chunk_01", "Assets/Chunks/chunk_01_phase_a.txt", "Assets/Chunks/chunk_01_phase_b.txt" },
            { "chunk_02", "Assets/Chunks/chunk_02_phase_a.txt", "Assets/Chunks/chunk_02_phase_b.txt" }
        };

        for (int i = 0; i < (int)(sizeof(chunkFiles) / sizeof(chunkFiles[0])); ++i) {
            char phaseAName[64] = { 0 };
            char phaseBName[64] = { 0 };
            int widthA = 0, heightA = 0, entryA = 0, exitA = 0, spawnA = 0;
            int widthB = 0, heightB = 0, entryB = 0, exitB = 0, spawnB = 0;
            std::vector<std::string> rowsA;
            std::vector<std::string> rowsB;

            const bool loadedA = ParseChunkFile(chunkFiles[i].phaseAPath, phaseAName, &widthA, &heightA, &entryA, &exitA, &spawnA, rowsA);
            const bool loadedB = ParseChunkFile(chunkFiles[i].phaseBPath, phaseBName, &widthB, &heightB, &entryB, &exitB, &spawnB, rowsB);

            if (!loadedA || !loadedB) continue;

            ChunkDefinition chunk{};
            std::memset(chunk.name, 0, sizeof(chunk.name));
            strncpy_s(chunk.name, sizeof(chunk.name), chunkFiles[i].baseName, _TRUNCATE);
            chunk.width = CHUNK_WIDTH;
            chunk.height = CHUNK_HEIGHT;
            chunk.entryRow = entryA;
            chunk.exitRow = exitA;
            chunk.spawnRow = spawnA;
            chunk.phaseARows = rowsA;
            chunk.phaseBRows = rowsB;
            gChunkLibrary.push_back(chunk);
        }

        if (gChunkLibrary.empty()) {
            std::printf("WARNING: No external chunk files loaded. Falling back to built-in chunk definitions.\n");
            BuildFallbackChunkLibrary();
        }
    }

    // World Generation & Setup

    static const ChunkDefinition* GetChunkDefinition(int chunkIndex)
    {
        if (chunkIndex < 0 || chunkIndex >= (int)gChunkLibrary.size()) return nullptr;
        return &gChunkLibrary[chunkIndex];
    }

    static const std::vector<std::string>& GetRowsForChunk(int chunkIndex, bool usePhaseA)
    {
        static const std::vector<std::string> emptyRows;
        const ChunkDefinition* chunk = GetChunkDefinition(chunkIndex);
        if (!chunk) return emptyRows;
        return usePhaseA ? chunk->phaseARows : chunk->phaseBRows;
    }

    // Check if the exit row of the previous chunk aligns reasonably well 
    // with the entry row of the next chunk (so the jump is possible).
    static bool IsForwardCompatible(int fromChunkIndex, int toChunkIndex)
    {
        const ChunkDefinition* fromChunk = GetChunkDefinition(fromChunkIndex);
        const ChunkDefinition* toChunk = GetChunkDefinition(toChunkIndex);
        if (!fromChunk || !toChunk) return false;

        const int exitRow = ClampRow(fromChunk->exitRow);
        const int entryRow = ClampRow(toChunk->entryRow);
        const int rowDrop = entryRow - exitRow;
        return (rowDrop >= 0) && (rowDrop <= MAX_FORWARD_DROP_ROWS);
    }

    static int ChooseForwardCompatibleChunk(int fromChunkIndex)
    {
        std::vector<int> compatible;
        for (int i = 0; i < (int)gChunkLibrary.size(); ++i) {
            if (IsForwardCompatible(fromChunkIndex, i)) {
                compatible.push_back(i);
            }
        }
        if (compatible.empty()) return (gChunkLibrary.empty() ? 0 : rand() % (int)gChunkLibrary.size());
        return compatible[rand() % (int)compatible.size()];
    }

    static int ChooseBackwardCompatibleChunk(int intoChunkIndex)
    {
        std::vector<int> compatible;
        for (int i = 0; i < (int)gChunkLibrary.size(); ++i) {
            if (IsForwardCompatible(i, intoChunkIndex)) {
                compatible.push_back(i);
            }
        }
        if (compatible.empty()) return (gChunkLibrary.empty() ? 0 : rand() % (int)gChunkLibrary.size());
        return compatible[rand() % (int)compatible.size()];
    }

    static void AddPlatformRect(
        std::vector<Platform>& outPlatforms,
        std::vector<AABB>& outCollisionRects,
        float centerX, float centerY, float width, float height, bool isTimedPlatform)
    {
        Platform platform{};
        platform.Current_State = 1;
        platform.rotation = 0.0f;
        platform.pTex = pTexPlatform;
        platform.color = 0xFFFFFFFF;
        platform.scale.x = width;
        platform.scale.y = height;
        platform.position.x = centerX;
        platform.position.y = centerY;
        platform.standTimer = 0.0f;
        platform.respawnTimer = 0.0f;
        platform.isCollapsed = 0;
        platform.isTimedPlatform = isTimedPlatform ? 1 : 0;
        outPlatforms.push_back(platform);

        if (platform.Current_State != 0 && !platform.isCollapsed) {
            AABB bounds;
            bounds.min.x = centerX - (width * 0.5f);
            bounds.max.x = centerX + (width * 0.5f);
            bounds.min.y = centerY - (height * 0.5f);
            bounds.max.y = centerY + (height * 0.5f);
            outCollisionRects.push_back(bounds);
        }
    }

    // Parses a specific Phase (A or B) of the current chunk window and generates physical platforms
    static void BuildWorldForPhase(
        bool usePhaseA,
        std::vector<Platform>& outPlatforms,
        std::vector<AABB>& outCollisionRects,
        std::vector<AEVec2>& outPickupAnchors,
        std::vector<float>& outHazardColumns)
    {
        outPlatforms.clear();
        outCollisionRects.clear();
        outPickupAnchors.clear();
        outHazardColumns.clear();

        for (int chunkSlot = 0; chunkSlot < (int)gChunkWindow.size(); ++chunkSlot) {
            const ChunkInstance& instance = gChunkWindow[chunkSlot];
            const ChunkDefinition* activeChunk = GetChunkDefinition(instance.chunkIndex);
            if (!activeChunk) continue;

            const std::vector<std::string>& rows = GetRowsForChunk(instance.chunkIndex, usePhaseA);
            if (rows.empty()) continue;

            // Generate hazard drop columns based on the full width
            for (int col = 0; col < activeChunk->width; ++col) {
                outHazardColumns.push_back(TileCenterX(instance.centerX, col));
            }

            // Generate platforms by merging horizontal runs of '1's into single large rectangles
            for (int row = 0; row < activeChunk->height; ++row) {
                int runStart = -1;
                for (int col = 0; col <= activeChunk->width; ++col) {
                    const bool isSolid = (col < activeChunk->width) && (rows[row][col] == '1');

                    // Found start of platform
                    if (isSolid && runStart < 0) {
                        runStart = col;
                    }

                    // Reached end of platform run, generate the physics rect
                    if ((!isSolid || col == activeChunk->width) && runStart >= 0) {
                        const int runEnd = col - 1;
                        const int tileCount = (runEnd - runStart) + 1;
                        const float width = tileCount * TILE_WIDTH;
                        const float centerX = instance.centerX + CHUNK_LEFT_X + ((float)runStart * TILE_WIDTH) + (width * 0.5f);
                        const float centerY = TileCenterY(row);

                        AddPlatformRect(outPlatforms, outCollisionRects, centerX, centerY, width, TILE_HEIGHT, true);
                        runStart = -1;
                    }
                }
            }

            // Find safe anchor points for spawning pickups (must have empty space above them)
            for (int row = 0; row < activeChunk->height; ++row) {
                for (int col = 0; col < activeChunk->width; ++col) {
                    if (rows[row][col] != '1') continue;

                    const bool emptyAbove = (row == 0) || (rows[row - 1][col] == '0');
                    if (!emptyAbove) continue;

                    AEVec2 anchor;
                    anchor.x = TileCenterX(instance.centerX, col);
                    anchor.y = TileCenterY(row) + (TILE_HEIGHT * 0.5f) + PICKUP_SPAWN_OFFSET_Y;
                    outPickupAnchors.push_back(anchor);
                }
            }
        }
    }

    static void CopyWorldState(
        const std::vector<Platform>& inPlatforms,
        const std::vector<AABB>& inCollisionRects,
        const std::vector<AEVec2>& inPickupAnchors,
        const std::vector<float>& inHazardColumns)
    {
        gActivePlatforms = inPlatforms;
        gCollisionRects = inCollisionRects;
        gPickupAnchors = inPickupAnchors;
        gHazardColumns = inHazardColumns;
    }

    static void BuildCurrentPhaseWorld()
    {
        std::vector<Platform> builtPlatforms;
        std::vector<AABB> builtCollisionRects;
        std::vector<AEVec2> builtPickupAnchors;
        std::vector<float> builtHazardColumns;

        BuildWorldForPhase(gIsPhaseA, builtPlatforms, builtCollisionRects, builtPickupAnchors, builtHazardColumns);
        CopyWorldState(builtPlatforms, builtCollisionRects, builtPickupAnchors, builtHazardColumns);
    }

    static void BuildTargetPhaseWorld(bool targetPhaseIsA)
    {
        BuildWorldForPhase(targetPhaseIsA, gTargetPlatforms, gTargetCollisionRects, gTargetPickupAnchors, gTargetHazardColumns);
    }

    // Phase Transition Animation Logic

    // Calculate how "similar" two platforms are to decide if we should lerp between them.
    static float PlatformMatchCost(const Platform& a, const Platform& b)
    {
        const float dx = std::fabs(a.position.x - b.position.x);
        const float dy = std::fabs(a.position.y - b.position.y);
        const float dw = std::fabs(a.scale.x - b.scale.x);
        const float dh = std::fabs(a.scale.y - b.scale.y);

        // Weight Y changes heavily so platforms mostly slide horizontally instead of teleporting vertically
        return dx + (dy * 4.0f) + dw + dh;
    }

    static bool PlatformsEquivalent(const Platform& a, const Platform& b)
    {
        return NearlyEqual(a.position.x, b.position.x, 1.0f) &&
            NearlyEqual(a.position.y, b.position.y, 1.0f) &&
            NearlyEqual(a.scale.x, b.scale.x, 1.0f) &&
            NearlyEqual(a.scale.y, b.scale.y, 1.0f);
    }

    // Ensures that if a platform was collapsed or stood on in Phase A, it keeps that state in Phase B
    static void PreserveRuntimeStateForMatchedPlatforms(std::vector<Platform>& finalPlatforms)
    {
        for (int i = 0; i < (int)gAnimatedPlatforms.size(); ++i) {
            const AnimatedPlatform& animated = gAnimatedPlatforms[i];
            if (!animated.hasStart || !animated.hasEnd) continue;

            for (int j = 0; j < (int)finalPlatforms.size(); ++j) {
                if (PlatformsEquivalent(finalPlatforms[j], animated.endPlatform)) {
                    finalPlatforms[j].standTimer = animated.startPlatform.standTimer;
                    finalPlatforms[j].respawnTimer = animated.startPlatform.respawnTimer;
                    finalPlatforms[j].isCollapsed = animated.startPlatform.isCollapsed;
                    finalPlatforms[j].Current_State = animated.startPlatform.Current_State;
                    finalPlatforms[j].isTimedPlatform = animated.startPlatform.isTimedPlatform;
                    break;
                }
            }
        }
    }

    // Pairs up platforms from current phase to target phase.
    // Generates "Ghost" platforms for targets that have no match, and shrinking animations for sources that disappear.
    static void BuildTransitionPlan()
    {
        gAnimatedPlatforms.clear();
        gWarningFlashSourceIndices.clear();
        gWarningGhostPlatforms.clear();

        std::vector<bool> targetUsed(gTargetPlatforms.size(), false);

        for (int sourceIndex = 0; sourceIndex < (int)gActivePlatforms.size(); ++sourceIndex) {
            const Platform& sourcePlatform = gActivePlatforms[sourceIndex];

            int bestTargetIndex = -1;
            float bestCost = 1000000.0f;

            for (int targetIndex = 0; targetIndex < (int)gTargetPlatforms.size(); ++targetIndex) {
                if (targetUsed[targetIndex]) continue;
                if (gTargetPlatforms[targetIndex].Current_State == 0) continue;

                const float matchCost = PlatformMatchCost(sourcePlatform, gTargetPlatforms[targetIndex]);
                if (matchCost < bestCost) {
                    bestCost = matchCost;
                    bestTargetIndex = targetIndex;
                }
            }

            const float maxUsefulCost = 900.0f;
            if (bestTargetIndex >= 0 && bestCost <= maxUsefulCost) {
                targetUsed[bestTargetIndex] = true;

                AnimatedPlatform animated;
                animated.startPlatform = sourcePlatform;
                animated.endPlatform = gTargetPlatforms[bestTargetIndex];
                animated.hasStart = true;
                animated.hasEnd = true;
                gAnimatedPlatforms.push_back(animated);

                if (!PlatformsEquivalent(sourcePlatform, gTargetPlatforms[bestTargetIndex])) {
                    gWarningFlashSourceIndices.push_back(sourceIndex);
                    gWarningGhostPlatforms.push_back(gTargetPlatforms[bestTargetIndex]);
                }
            }
            else {
                // Platform will disappear, shrink it out
                AnimatedPlatform animated;
                animated.startPlatform = sourcePlatform;
                animated.endPlatform = sourcePlatform;
                animated.hasStart = true;
                animated.hasEnd = false;
                gAnimatedPlatforms.push_back(animated);
                gWarningFlashSourceIndices.push_back(sourceIndex);
            }
        }

        // Target platforms that had no match will pop in
        for (int targetIndex = 0; targetIndex < (int)gTargetPlatforms.size(); ++targetIndex) {
            if (targetUsed[targetIndex] || gTargetPlatforms[targetIndex].Current_State == 0) continue;

            AnimatedPlatform animated;
            animated.startPlatform = gTargetPlatforms[targetIndex];
            animated.endPlatform = gTargetPlatforms[targetIndex];
            animated.hasStart = false;
            animated.hasEnd = true;
            gAnimatedPlatforms.push_back(animated);
            gWarningGhostPlatforms.push_back(gTargetPlatforms[targetIndex]);
        }
    }

    static void BeginPhaseWarning()
    {
        if (gPhaseState != PHASE_STATE_STABLE || gChunkLibrary.empty()) return;
        BuildTargetPhaseWorld(!gIsPhaseA);
        BuildTransitionPlan();
        gPhaseState = PHASE_STATE_WARNING;
        gWarningTimer = 0.0f;
    }

    static Platform LerpPlatform(const Platform& startPlatform, const Platform& endPlatform, float t)
    {
        Platform current = startPlatform;
        current.position.x = startPlatform.position.x + ((endPlatform.position.x - startPlatform.position.x) * t);
        current.position.y = startPlatform.position.y + ((endPlatform.position.y - startPlatform.position.y) * t);
        current.scale.x = startPlatform.scale.x + ((endPlatform.scale.x - startPlatform.scale.x) * t);
        current.scale.y = startPlatform.scale.y + ((endPlatform.scale.y - startPlatform.scale.y) * t);

        current.standTimer = startPlatform.standTimer;
        current.respawnTimer = startPlatform.respawnTimer;
        current.isCollapsed = startPlatform.isCollapsed;
        current.Current_State = startPlatform.Current_State;
        current.isTimedPlatform = endPlatform.isTimedPlatform;
        return current;
    }

    static void StartPhaseTransition()
    {
        if (gPhaseState != PHASE_STATE_WARNING) return;
        gPhaseState = PHASE_STATE_TRANSITION;
        gTransitionTimer = 0.0f;
    }

    static void UpdateTransitionPlatforms()
    {
        const float rawProgress = (TRANSITION_DURATION > 0.0f) ? (gTransitionTimer / TRANSITION_DURATION) : 1.0f;
        float t = rawProgress;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        gActivePlatforms.clear();

        for (int i = 0; i < (int)gAnimatedPlatforms.size(); ++i) {
            const AnimatedPlatform& animated = gAnimatedPlatforms[i];
            Platform current;

            if (animated.hasStart && animated.hasEnd) {
                current = LerpPlatform(animated.startPlatform, animated.endPlatform, t);
                gActivePlatforms.push_back(current);
            }
            else if (animated.hasStart && !animated.hasEnd) { // Disappearing
                current = animated.startPlatform;
                current.scale.x = animated.startPlatform.scale.x * (1.0f - t);
                current.scale.y = animated.startPlatform.scale.y * (1.0f - (t * 0.5f));
                if (current.scale.x > 5.0f && current.scale.y > 5.0f) {
                    gActivePlatforms.push_back(current);
                }
            }
            else if (!animated.hasStart && animated.hasEnd) { // Appearing
                current = animated.endPlatform;
                current.scale.x = animated.endPlatform.scale.x * t;
                current.scale.y = animated.endPlatform.scale.y * (0.5f + (0.5f * t));
                current.standTimer = 0.0f;
                current.respawnTimer = 0.0f;
                current.isCollapsed = 0;
                current.Current_State = 1;
                if (current.scale.x > 5.0f && current.scale.y > 5.0f) {
                    gActivePlatforms.push_back(current);
                }
            }
        }
        RebuildCollisionRectsFromActivePlatforms();
    }

    static void FinishPhaseTransition()
    {
        gIsPhaseA = !gIsPhaseA;
        std::vector<Platform> finalPlatforms = gTargetPlatforms;
        PreserveRuntimeStateForMatchedPlatforms(finalPlatforms);

        CopyWorldState(finalPlatforms, gTargetCollisionRects, gTargetPickupAnchors, gTargetHazardColumns);
        RebuildCollisionRectsFromActivePlatforms();

        gPhaseState = PHASE_STATE_STABLE;
        gPhaseTimer = 0.0f;
        ClearPhaseTransitionData();
    }

    // Endless Streaming Window Logic

    // Sets up the initial 3 chunks (Behind Player, Current, Ahead of Player)
    static void BuildInitialWindow()
    {
        gChunkWindow.clear();
        if (gChunkLibrary.empty()) return;

        const int currentIndex = rand() % (int)gChunkLibrary.size();
        const int previousIndex = ChooseBackwardCompatibleChunk(currentIndex);
        const int nextIndex = ChooseForwardCompatibleChunk(currentIndex);

        ChunkInstance previousChunk{ previousIndex, -CHUNK_WORLD_WIDTH };
        ChunkInstance currentChunk{ currentIndex, 0.0f };
        ChunkInstance nextChunk{ nextIndex, CHUNK_WORLD_WIDTH };

        gChunkWindow.push_back(previousChunk);
        gChunkWindow.push_back(currentChunk);
        gChunkWindow.push_back(nextChunk);
    }

    // Pops the leftmost chunk and appends a new compatible chunk on the right.
    static void ShiftWindowForward()
    {
        if (gChunkWindow.size() < 3) return;

        gChunkWindow.erase(gChunkWindow.begin());

        const ChunkInstance& currentChunk = gChunkWindow[1];
        const int newNextIndex = ChooseForwardCompatibleChunk(currentChunk.chunkIndex);
        const float newNextCenterX = currentChunk.centerX + CHUNK_WORLD_WIDTH;
        gChunkWindow.push_back(ChunkInstance{ newNextIndex, newNextCenterX });

        if (gPhaseState == PHASE_STATE_STABLE) {
            BuildCurrentPhaseWorld();
        }
    }

    // Called every frame to check if player moved far enough to trigger a shift.
    static void MaintainStreamingWindow(float playerX)
    {
        if (gChunkWindow.size() < 3) return;
        if (gPhaseState != PHASE_STATE_STABLE) return; // Lock streaming during transitions

        const ChunkInstance& currentChunk = gChunkWindow[1];
        const float currentRightEdge = currentChunk.centerX + (CHUNK_WORLD_WIDTH * 0.5f);

        if (playerX > currentRightEdge) {
            ShiftWindowForward();
        }
    }

    // Game Logic

    static bool IsPlayerStandingOnPlatform(const Platform& platform, const AABB& playerAABB)
    {
        if (platform.Current_State == 0 || platform.isCollapsed || platform.isTimedPlatform == 0) return false;
        if (!hamster.isGrounded) return false;

        const float platformTop = platform.position.y + (platform.scale.y * 0.5f);
        const bool feetNearTop = std::fabs(playerAABB.min.y - platformTop) <= PLATFORM_STAND_EPSILON_Y;

        // Ensure hamster is actually horizontally within the platform bounds
        const bool overlapX = (playerAABB.max.x > (platform.position.x - (platform.scale.x * 0.5f) + 4.0f)) &&
            (playerAABB.min.x < (platform.position.x + (platform.scale.x * 0.5f) - 4.0f));

        return feetNearTop && overlapX;
    }

    // Handles the "Floor-is-lava" collapse mechanic
    static void UpdateTimedPlatforms(float dt)
    {
        if (gPhaseState != PHASE_STATE_STABLE) return;
        if (gActivePlatforms.empty()) return;

        const AABB playerAABB = Player_GetAABB(&hamster);
        int standingIndex = -1;

        // Detect which platform the player is currently on
        for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
            if (IsPlayerStandingOnPlatform(gActivePlatforms[i], playerAABB)) {
                standingIndex = i;
                break;
            }
        }

        // Increment timers and collapse if limit exceeded
        for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
            Platform& platform = gActivePlatforms[i];
            if (platform.isTimedPlatform == 0) continue;

            if (platform.isCollapsed) {
                platform.respawnTimer -= dt;
                if (platform.respawnTimer <= 0.0f) { // Time to respawn
                    platform.isCollapsed = 0;
                    platform.Current_State = 1;
                    platform.respawnTimer = 0.0f;
                    platform.standTimer = 0.0f;
                }
                continue;
            }

            if (i == standingIndex) {
                platform.standTimer += dt;
				if (platform.standTimer >= PLATFORM_STAND_LIMIT) { // Too slow, collapse the platform
                    platform.isCollapsed = 1;
                    platform.Current_State = 0;
                    platform.respawnTimer = PLATFORM_RESPAWN_TIME;
                    platform.standTimer = 0.0f;
                }
            }
        }

        RebuildCollisionRectsFromActivePlatforms();
    }

    static void DrawSinglePlatform(const Platform& platform, float alpha, float multiplyR, float multiplyG, float multiplyB)
    {
        if (!pMeshPlatform || platform.Current_State == 0 || platform.isCollapsed) return;

        AEGfxTextureSet(platform.pTex, 0, 0);
        AEGfxSetColorToMultiply(multiplyR, multiplyG, multiplyB, 1.0f);
        AEGfxSetTransparency(alpha);

        AEMtx33 scale, rot, trans, result;
        AEMtx33Scale(&scale, platform.scale.x, platform.scale.y);
        AEMtx33Rot(&rot, platform.rotation);
        AEMtx33Trans(&trans, platform.position.x, platform.position.y);
        AEMtx33Concat(&result, &rot, &scale);
        AEMtx33Concat(&result, &trans, &result);

        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshPlatform, AE_GFX_MDM_TRIANGLES);
    }

    static bool ShouldFlashWarningPlatform(int sourceIndex)
    {
        for (int i = 0; i < (int)gWarningFlashSourceIndices.size(); ++i) {
            if (gWarningFlashSourceIndices[i] == sourceIndex) return true;
        }
        return false;
    }
}

// System Functions

void ChunkMap_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshPlatform = AEGfxMeshEnd();

    pTexPlatform = AEGfxTextureLoad("Assets/ground_green.png");

    gChunkLibrary.clear();
    LoadChunkLibraryFromFiles();
}

void ChunkMap_Init()
{
    if (gChunkLibrary.empty()) {
        BuildFallbackChunkLibrary();
    }

    gIsPhaseA = true;
    gPhaseState = PHASE_STATE_STABLE;
    gPhaseTimer = 0.0f;
    ClearPhaseTransitionData();

    // Setup initial 3-chunk window and spawn collision
    BuildInitialWindow();
    BuildCurrentPhaseWorld();
    RebuildCollisionRectsFromActivePlatforms();
}

void ChunkMap_Update(float dt, float playerX)
{
    if (dt < 0.0f) dt = 0.0f;

    if (!gChunkLibrary.empty()) {
        if (gPhaseState == PHASE_STATE_STABLE) {
            gPhaseTimer += dt;
            UpdateTimedPlatforms(dt);

            // Time's up, trigger the Phase warning
            if (gPhaseTimer >= GetStableDuration()) {
                BeginPhaseWarning();
            }
        }
        else if (gPhaseState == PHASE_STATE_WARNING) {
            gWarningTimer += dt;
            if (gWarningTimer >= WARNING_DURATION) {
                StartPhaseTransition();
            }
        }
        else if (gPhaseState == PHASE_STATE_TRANSITION) {
            gTransitionTimer += dt;
            UpdateTransitionPlatforms();
            if (gTransitionTimer >= TRANSITION_DURATION) {
                FinishPhaseTransition();
            }
        }
    }

    // Keep generating new chunks ahead of the player as they run right
    MaintainStreamingWindow(playerX);
}

void ChunkMap_Draw()
{
    if (!pMeshPlatform) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Render Phase Warning (Blinking Red)
    if (gPhaseState == PHASE_STATE_WARNING) {
        const float pulse = 0.65f + (0.35f * (0.5f + 0.5f * sinf(gWarningTimer * WARNING_FLASH_SPEED)));

        for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
            if (gActivePlatforms[i].Current_State == 0 || gActivePlatforms[i].isCollapsed) continue;

            if (ShouldFlashWarningPlatform(i)) {
                DrawSinglePlatform(gActivePlatforms[i], 1.0f, 1.0f, pulse, pulse);
            }
            else {
                DrawSinglePlatform(gActivePlatforms[i], 1.0f, 1.0f, 1.0f, 1.0f);
            }
        }

        // Draw translucent "Ghost" blocks showing where platforms are about to appear
        for (int i = 0; i < (int)gWarningGhostPlatforms.size(); ++i) {
            DrawSinglePlatform(gWarningGhostPlatforms[i], 0.25f + (0.15f * pulse), 0.7f, 1.0f, 0.7f);
        }
    }
    // Render Phase Transition (Lerping)
    else if (gPhaseState == PHASE_STATE_TRANSITION) {
        const float t = (TRANSITION_DURATION > 0.0f) ? (gTransitionTimer / TRANSITION_DURATION) : 1.0f;

        for (int i = 0; i < (int)gAnimatedPlatforms.size(); ++i) {
            const AnimatedPlatform& animated = gAnimatedPlatforms[i];

            if (animated.hasStart && animated.hasEnd) {
                Platform current = LerpPlatform(animated.startPlatform, animated.endPlatform, t);
                DrawSinglePlatform(current, 1.0f, 1.0f, 1.0f, 1.0f);
            }
            else if (animated.hasStart && !animated.hasEnd) { // Shrinking away
                Platform current = animated.startPlatform;
                current.scale.x = animated.startPlatform.scale.x * (1.0f - t);
                current.scale.y = animated.startPlatform.scale.y * (1.0f - (t * 0.5f));
                current.isCollapsed = 0;
                current.Current_State = 1;
                if (current.scale.x > 5.0f && current.scale.y > 5.0f) {
                    DrawSinglePlatform(current, 1.0f - t, 1.0f, 0.8f, 0.8f);
                }
            }
            else if (!animated.hasStart && animated.hasEnd) { // Growing in
                Platform current = animated.endPlatform;
                current.scale.x = animated.endPlatform.scale.x * t;
                current.scale.y = animated.endPlatform.scale.y * (0.5f + (0.5f * t));
                current.isCollapsed = 0;
                current.Current_State = 1;
                if (current.scale.x > 5.0f && current.scale.y > 5.0f) {
                    DrawSinglePlatform(current, t, 0.8f, 1.0f, 0.8f);
                }
            }
        }
    }
    // Normal Gameplay Rendering
    else {
        for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
            if (gActivePlatforms[i].Current_State == 0 || gActivePlatforms[i].isCollapsed) continue;

            // Flash red rapidly if the platform is about to break under the player
            if (gActivePlatforms[i].isTimedPlatform) {
                const float warningStart = PLATFORM_STAND_LIMIT - PLATFORM_WARNING_WINDOW;

                if (gActivePlatforms[i].standTimer >= warningStart) {
                    const float warningElapsed = gActivePlatforms[i].standTimer - warningStart;
                    int blinkIndex = (int)(warningElapsed / PLATFORM_BLINK_INTERVAL);
                    if (blinkIndex < 0) blinkIndex = 0;
                    if (blinkIndex >= PLATFORM_BLINK_COUNT) blinkIndex = PLATFORM_BLINK_COUNT - 1;

                    const bool blinkOn = (blinkIndex % 2) == 0;
                    const float alpha = blinkOn ? 1.0f : 0.25f;

                    DrawSinglePlatform(gActivePlatforms[i], alpha, 1.0f, 0.35f, 0.35f);
                    continue;
                }
            }
            DrawSinglePlatform(gActivePlatforms[i], 1.0f, 1.0f, 1.0f, 1.0f);
        }
    }

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetTransparency(1.0f);
}

void ChunkMap_Unload()
{
    gChunkWindow.clear();
    gActivePlatforms.clear();
    gCollisionRects.clear();
    gPickupAnchors.clear();
    gHazardColumns.clear();
    gChunkLibrary.clear();
    ClearPhaseTransitionData();

    if (pMeshPlatform) {
        AEGfxMeshFree(pMeshPlatform);
        pMeshPlatform = nullptr;
    }

    if (pTexPlatform) {
        AEGfxTextureUnload(pTexPlatform);
        pTexPlatform = nullptr;
    }
}

// Public Interface

const Platform* ChunkMap_GetPlatforms()
{
    if (gActivePlatforms.empty()) return nullptr;
    return &gActivePlatforms[0];
}

int ChunkMap_GetPlatformCount()
{
    return (int)gActivePlatforms.size();
}

void ChunkMap_GetCollisionRectsNear(const AABB& area, std::vector<AABB>& outRects)
{
    outRects.clear();

    AABB query = area;
    query.min.x -= 200.0f;
    query.max.x += 200.0f;
    query.min.y -= 200.0f;
    query.max.y += 200.0f;

    for (int i = 0; i < (int)gCollisionRects.size(); ++i) {
        if (CollisionIntersection_RectRect(query, gCollisionRects[i])) {
            outRects.push_back(gCollisionRects[i]);
        }
    }
}

bool ChunkMap_GetRandomSpawnPlatformPosition(float* outX, float* outY)
{
    if (!outX || !outY) return false;

    std::vector<int> candidates;
    for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
        if (gActivePlatforms[i].Current_State == 0 || gActivePlatforms[i].isCollapsed) continue;
        candidates.push_back(i);
    }

    if (candidates.empty()) return false;

    const int index = candidates[rand() % (int)candidates.size()];
    const Platform& platform = gActivePlatforms[index];
    *outX = platform.position.x;
    *outY = platform.position.y + (platform.scale.y * 0.5f) + PICKUP_SPAWN_OFFSET_Y;
    return true;
}

bool ChunkMap_GetRandomHazardSpawnX(float* outX)
{
    if (!outX || gHazardColumns.empty()) return false;

    const int index = rand() % (int)gHazardColumns.size();
    *outX = gHazardColumns[index];
    return true;
}

bool ChunkMap_GetPlayerSpawnPosition(float* outX, float* outY)
{
    if (!outX || !outY || gChunkWindow.size() < 2) return false;

    const ChunkInstance& currentChunkInstance = gChunkWindow[1];
    const ChunkDefinition* activeChunk = GetChunkDefinition(currentChunkInstance.chunkIndex);
    if (!activeChunk) return false;

    const std::vector<std::string>& rows = GetRowsForChunk(currentChunkInstance.chunkIndex, gIsPhaseA);
    if (rows.empty()) return false;

    int spawnRow = ClampRow(activeChunk->spawnRow);

    // Look for a valid '1' block in the specified spawn row
    for (int col = 0; col < activeChunk->width; ++col) {
        if (rows[spawnRow][col] != '1') continue;

        *outX = TileCenterX(currentChunkInstance.centerX, col);
        *outY = TileCenterY(spawnRow) + (TILE_HEIGHT * 0.5f) + PLAYER_SPAWN_OFFSET_Y;
        return true;
    }

    // Fallback: Just spawn on top of the highest valid tile we can find
    for (int row = activeChunk->height - 1; row >= 0; --row) {
        for (int col = 0; col < activeChunk->width; ++col) {
            if (rows[row][col] != '1') continue;

            const bool emptyAbove = (row == 0) || (rows[row - 1][col] == '0');
            if (!emptyAbove) continue;

            *outX = TileCenterX(currentChunkInstance.centerX, col);
            *outY = TileCenterY(row) + (TILE_HEIGHT * 0.5f) + PLAYER_SPAWN_OFFSET_Y;
            return true;
        }
    }

    return false;
}

void ChunkMap_ForcePhase(bool usePhaseA)
{
    if (gChunkLibrary.empty()) return;

    gIsPhaseA = usePhaseA;
    gPhaseState = PHASE_STATE_STABLE;
    gPhaseTimer = 0.0f;
    ClearPhaseTransitionData();
    BuildCurrentPhaseWorld();
    RebuildCollisionRectsFromActivePlatforms();
}

bool ChunkMap_IsPhaseA()
{
    return gIsPhaseA;
}

bool ChunkMap_IsPhaseWarning()
{
    return gPhaseState == PHASE_STATE_WARNING;
}

bool ChunkMap_IsPhaseTransition()
{
    return gPhaseState == PHASE_STATE_TRANSITION;
}

float ChunkMap_GetPhaseTimer()
{
    if (gPhaseState == PHASE_STATE_WARNING) {
        return GetStableDuration() + gWarningTimer;
    }
    if (gPhaseState == PHASE_STATE_TRANSITION) {
        return GetStableDuration() + WARNING_DURATION + gTransitionTimer;
    }
    return gPhaseTimer;
}

float ChunkMap_GetPhaseWarningTimeRemaining()
{
    if (gPhaseState != PHASE_STATE_WARNING) return 0.0f;

    const float remaining = WARNING_DURATION - gWarningTimer;
    return (remaining > 0.0f) ? remaining : 0.0f;
}

float ChunkMap_GetPhaseTransitionProgress()
{
    if (gPhaseState != PHASE_STATE_TRANSITION || TRANSITION_DURATION <= 0.0f) return 0.0f;

    float progress = gTransitionTimer / TRANSITION_DURATION;
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;
    return progress;
}