void mainmenu_init();
void mainmenu_update();
void mainmenu_draw();
void gameover_draw();
void mainmenu_free();

extern AEAudio audio;
extern AEAudioGroup bgm;

bool isHover(AEVec2 p, AEVec2 c);
void drawButton(AEVec2 pos, bool hover);