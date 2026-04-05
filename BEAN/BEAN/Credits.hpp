//Yun Xi
#pragma once

// Credits Screen Lifecycle

// Allocates memory and loads external assets for the development team screen.
// This includes the rounded button meshes, the DigiPen logo texture, 
// and the specific fonts used for headers and names.
void Credits_Load();

// Resets the scroll position and animation timers.
// Called every time the user enters the Credits screen from the Main Menu.
void Credits_Init();

// Handles the scrolling logic and button interaction.
// Automatically increments the vertical scroll offset and monitors the 
// mouse for hover and click events on the "Back" button.
void Credits_Update();

// Renders the moving credits list.
// Draws the DigiPen logo, the categorized team roles (Members, Instructors, President), 
// and the static, bobbing "Back" button at the bottom.
void Credits_Draw();

// Safely releases all resources loaded for this state.
// Frees the vertex meshes, unloads the logo texture, and destroys the 
// font pointers to ensure no memory leaks occur.
void Credits_Unload();