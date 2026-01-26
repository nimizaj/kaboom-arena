extern float const gameDt;
AEGfxVertexList* sqrMesh(unsigned int colour);
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h);
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h);
