// ============================================================
// path: BEAN/BEAN/ChunkMap.cpp
// ============================================================
#include "ChunkMap.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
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

    static AEGfxVertexList* pMeshPlatform = nullptr;
    static AEGfxTexture* pTexPlatform = nullptr;

    static std::vector<ChunkDefinition> gChunkLibrary;
    static std::vector<Platform> gActivePlatforms;
    static std::vector<AABB> gCollisionRects;
    static std::vector<AEVec2> gPickupAnchors;
    static std::vector<float> gHazardColumns;

    static int gActiveChunkIndex = 0;
    static bool gIsPhaseA = true;
    static float gPhaseTimer = 0.0f;

    static const int CHUNK_WIDTH = 24;
    static const int CHUNK_HEIGHT = 12;
    static const float TILE_WIDTH = 64.0f;
    static const float TILE_HEIGHT = 60.0f;
    static const float CHUNK_LEFT_X = -768.0f;
    static const float CHUNK_TOP_Y = 240.0f;
    static const float PLAYER_SPAWN_OFFSET_Y = 65.0f;
    static const float PICKUP_SPAWN_OFFSET_Y = 45.0f;
    static const float PHASE_SWITCH_INTERVAL = 15.0f;

    static float TileCenterX(int column)
    {
        return CHUNK_LEFT_X + ((float)column * TILE_WIDTH) + (TILE_WIDTH * 0.5f);
    }

    static float TileCenterY(int row)
    {
        return CHUNK_TOP_Y - ((float)row * TILE_HEIGHT) - (TILE_HEIGHT * 0.5f);
    }

    static std::string Trim(const std::string& input)
    {
        const size_t start = input.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) {
            return std::string();
        }

        const size_t end = input.find_last_not_of(" \t\r\n");
        return input.substr(start, (end - start) + 1);
    }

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
            if (line.empty()) {
                continue;
            }

            if (readingRows) {
                if (line == "END") {
                    break;
                }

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
            else if (key == "WIDTH") {
                stream >> *outWidth;
            }
            else if (key == "HEIGHT") {
                stream >> *outHeight;
            }
            else if (key == "ENTRY_ROW") {
                stream >> *outEntryRow;
            }
            else if (key == "EXIT_ROW") {
                stream >> *outExitRow;
            }
            else if (key == "SPAWN_ROW") {
                stream >> *outSpawnRow;
            }
            else if (key == "ROWS") {
                readingRows = true;
            }
        }

        if (*outWidth != CHUNK_WIDTH || *outHeight != CHUNK_HEIGHT) {
            std::printf("WARNING: Chunk file %s has invalid size metadata. Expected %dx%d.\n",
                filePath, CHUNK_WIDTH, CHUNK_HEIGHT);
            return false;
        }

        if ((int)outRows.size() != CHUNK_HEIGHT) {
            std::printf("WARNING: Chunk file %s has %d rows. Expected %d.\n",
                filePath, (int)outRows.size(), CHUNK_HEIGHT);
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

    static void AddFallbackChunk(
        const char* name,
        int entryRow,
        int exitRow,
        int spawnRow,
        const char* const* phaseARows,
        const char* const* phaseBRows)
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
            "000000000000000000111000",
            "000000000001110000000000",
            "000000111000000000000000",
            "000000000000000111000000",
            "000111000000000000000000",
            "000000000111000000000000",
            "011100000000001110000000",
            "000000000000000000000000",
            "111111111111111111111111"
        };

        static const char* chunk01B[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000001110000",
            "000000001110000000000000",
            "000111000000000000000000",
            "000000000000111000000000",
            "000000111000000000000000",
            "000000000001110000000000",
            "000001110000000001110000",
            "000000000000000000000000",
            "111111111111111111111111"
        };

        static const char* chunk02A[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000111000000000000",
            "000000000000000000001110",
            "000111000000000111000000",
            "000000000000000000000000",
            "000000111000000000000000",
            "000000000000111000000000",
            "000001110000000000000111",
            "000000000000000000000000",
            "111111111111111111111111"
        };

        static const char* chunk02B[CHUNK_HEIGHT] = {
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000000000000",
            "000000000000000111000000",
            "000000001110000000000000",
            "000000000000000000001110",
            "000111000000111000000000",
            "000000000000000000000000",
            "000000111000000000000000",
            "011100000000000111000000",
            "000000000000000000000000",
            "111111111111111111111111"
        };

        AddFallbackChunk("chunk_01", 9, 3, 9, chunk01A, chunk01B);
        AddFallbackChunk("chunk_02", 9, 3, 9, chunk02A, chunk02B);
    }

    static void LoadChunkLibraryFromFiles()
    {
        struct ChunkFilePair
        {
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

            const bool loadedA = ParseChunkFile(
                chunkFiles[i].phaseAPath,
                phaseAName,
                &widthA,
                &heightA,
                &entryA,
                &exitA,
                &spawnA,
                rowsA);

            const bool loadedB = ParseChunkFile(
                chunkFiles[i].phaseBPath,
                phaseBName,
                &widthB,
                &heightB,
                &entryB,
                &exitB,
                &spawnB,
                rowsB);

            if (!loadedA || !loadedB) {
                continue;
            }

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

    static const ChunkDefinition* GetActiveChunk()
    {
        if (gChunkLibrary.empty()) {
            return nullptr;
        }

        if (gActiveChunkIndex < 0 || gActiveChunkIndex >= (int)gChunkLibrary.size()) {
            return &gChunkLibrary[0];
        }

        return &gChunkLibrary[gActiveChunkIndex];
    }

    static const std::vector<std::string>& GetActiveRows()
    {
        static const std::vector<std::string> emptyRows;
        const ChunkDefinition* activeChunk = GetActiveChunk();
        if (!activeChunk) {
            return emptyRows;
        }

        return gIsPhaseA ? activeChunk->phaseARows : activeChunk->phaseBRows;
    }

    static void RebuildActiveCollisionAndSpawnData()
    {
        gActivePlatforms.clear();
        gCollisionRects.clear();
        gPickupAnchors.clear();
        gHazardColumns.clear();

        const ChunkDefinition* activeChunk = GetActiveChunk();
        if (!activeChunk) {
            return;
        }

        const std::vector<std::string>& rows = GetActiveRows();
        if (rows.empty()) {
            return;
        }

        for (int col = 0; col < activeChunk->width; ++col) {
            gHazardColumns.push_back(TileCenterX(col));
        }

        for (int row = 0; row < activeChunk->height; ++row) {
            int runStart = -1;

            for (int col = 0; col <= activeChunk->width; ++col) {
                const bool isSolid = (col < activeChunk->width) && (rows[row][col] == '1');

                if (isSolid && runStart < 0) {
                    runStart = col;
                }

                if ((!isSolid || col == activeChunk->width) && runStart >= 0) {
                    const int runEnd = col - 1;
                    const int tileCount = (runEnd - runStart) + 1;

                    Platform platform;
                    platform.Current_State = 1;
                    platform.rotation = 0.0f;
                    platform.pTex = pTexPlatform;
                    platform.color = 0xFFFFFFFF;
                    platform.scale.x = tileCount * TILE_WIDTH;
                    platform.scale.y = TILE_HEIGHT;
                    platform.position.x = CHUNK_LEFT_X + ((float)runStart * TILE_WIDTH) + (platform.scale.x * 0.5f);
                    platform.position.y = TileCenterY(row);
                    gActivePlatforms.push_back(platform);

                    AABB bounds;
                    bounds.min.x = platform.position.x - (platform.scale.x * 0.5f);
                    bounds.max.x = platform.position.x + (platform.scale.x * 0.5f);
                    bounds.min.y = platform.position.y - (platform.scale.y * 0.5f);
                    bounds.max.y = platform.position.y + (platform.scale.y * 0.5f);
                    gCollisionRects.push_back(bounds);

                    runStart = -1;
                }
            }
        }

        for (int row = 0; row < activeChunk->height; ++row) {
            for (int col = 0; col < activeChunk->width; ++col) {
                if (rows[row][col] != '1') {
                    continue;
                }

                const bool emptyAbove = (row == 0) || (rows[row - 1][col] == '0');
                if (!emptyAbove) {
                    continue;
                }

                if (row == activeChunk->height - 1) {
                    continue;
                }

                AEVec2 anchor;
                anchor.x = TileCenterX(col);
                anchor.y = TileCenterY(row) + (TILE_HEIGHT * 0.5f) + PICKUP_SPAWN_OFFSET_Y;
                gPickupAnchors.push_back(anchor);
            }
        }

        if (gPickupAnchors.empty()) {
            for (int col = 0; col < activeChunk->width; ++col) {
                if (rows[activeChunk->height - 1][col] != '1') {
                    continue;
                }

                AEVec2 anchor;
                anchor.x = TileCenterX(col);
                anchor.y = TileCenterY(activeChunk->height - 1) + (TILE_HEIGHT * 0.5f) + PICKUP_SPAWN_OFFSET_Y;
                gPickupAnchors.push_back(anchor);
            }
        }
    }

    static void ApplyPhaseSwitch()
    {
        gIsPhaseA = !gIsPhaseA;
        RebuildActiveCollisionAndSpawnData();

        const ChunkDefinition* activeChunk = GetActiveChunk();
        if (activeChunk) {
            std::printf("Chunk phase switched: %s -> %s\n",
                activeChunk->name,
                gIsPhaseA ? "A" : "B");
        }
    }
}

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
    gPhaseTimer = 0.0f;

    if (!gChunkLibrary.empty()) {
        gActiveChunkIndex = rand() % (int)gChunkLibrary.size();
    }
    else {
        gActiveChunkIndex = 0;
    }

    RebuildActiveCollisionAndSpawnData();
}

void ChunkMap_Update(float dt, float playerX)
{
    (void)playerX;

    if (dt <= 0.0f || gChunkLibrary.empty()) {
        return;
    }

    gPhaseTimer += dt;

    while (gPhaseTimer >= PHASE_SWITCH_INTERVAL) {
        gPhaseTimer -= PHASE_SWITCH_INTERVAL;
        ApplyPhaseSwitch();
    }
}

void ChunkMap_Draw()
{
    if (!pMeshPlatform) {
        return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    for (int i = 0; i < (int)gActivePlatforms.size(); ++i) {
        if (gActivePlatforms[i].Current_State == 0) {
            continue;
        }

        AEGfxTextureSet(gActivePlatforms[i].pTex, 0, 0);

        AEMtx33 scale;
        AEMtx33 rot;
        AEMtx33 trans;
        AEMtx33 result;
        AEMtx33Scale(&scale, gActivePlatforms[i].scale.x, gActivePlatforms[i].scale.y);
        AEMtx33Rot(&rot, gActivePlatforms[i].rotation);
        AEMtx33Trans(&trans, gActivePlatforms[i].position.x, gActivePlatforms[i].position.y);
        AEMtx33Concat(&result, &rot, &scale);
        AEMtx33Concat(&result, &trans, &result);

        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshPlatform, AE_GFX_MDM_TRIANGLES);
    }
}

void ChunkMap_Unload()
{
    gActivePlatforms.clear();
    gCollisionRects.clear();
    gPickupAnchors.clear();
    gHazardColumns.clear();
    gChunkLibrary.clear();

    if (pMeshPlatform) {
        AEGfxMeshFree(pMeshPlatform);
        pMeshPlatform = nullptr;
    }

    if (pTexPlatform) {
        AEGfxTextureUnload(pTexPlatform);
        pTexPlatform = nullptr;
    }
}

const Platform* ChunkMap_GetPlatforms()
{
    if (gActivePlatforms.empty()) {
        return nullptr;
    }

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
    if (!outX || !outY || gPickupAnchors.empty()) {
        return false;
    }

    const int index = rand() % (int)gPickupAnchors.size();
    *outX = gPickupAnchors[index].x;
    *outY = gPickupAnchors[index].y;
    return true;
}

bool ChunkMap_GetRandomHazardSpawnX(float* outX)
{
    if (!outX || gHazardColumns.empty()) {
        return false;
    }

    const int index = rand() % (int)gHazardColumns.size();
    *outX = gHazardColumns[index];
    return true;
}

bool ChunkMap_GetPlayerSpawnPosition(float* outX, float* outY)
{
    if (!outX || !outY) {
        return false;
    }

    const ChunkDefinition* activeChunk = GetActiveChunk();
    if (!activeChunk) {
        return false;
    }

    const std::vector<std::string>& rows = GetActiveRows();
    if (rows.empty()) {
        return false;
    }

    int spawnRow = activeChunk->spawnRow;
    if (spawnRow < 0) {
        spawnRow = 0;
    }
    if (spawnRow > activeChunk->height - 1) {
        spawnRow = activeChunk->height - 1;
    }

    for (int col = 0; col < activeChunk->width; ++col) {
        if (rows[spawnRow][col] != '1') {
            continue;
        }

        *outX = TileCenterX(col);
        *outY = TileCenterY(spawnRow) + (TILE_HEIGHT * 0.5f) + PLAYER_SPAWN_OFFSET_Y;
        return true;
    }

    for (int row = activeChunk->height - 1; row >= 0; --row) {
        for (int col = 0; col < activeChunk->width; ++col) {
            if (rows[row][col] != '1') {
                continue;
            }

            const bool emptyAbove = (row == 0) || (rows[row - 1][col] == '0');
            if (!emptyAbove) {
                continue;
            }

            *outX = TileCenterX(col);
            *outY = TileCenterY(row) + (TILE_HEIGHT * 0.5f) + PLAYER_SPAWN_OFFSET_Y;
            return true;
        }
    }

    return false;
}

bool ChunkMap_IsPhaseA()
{
    return gIsPhaseA;
}

float ChunkMap_GetPhaseTimer()
{
    return gPhaseTimer;
}
