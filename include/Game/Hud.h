#pragma once
#include <string>
#include <vector>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/InstanceBuffer.h"
#include "Graphics/Texture.h"
#include "Maths/Matrix.h"

// The letters we can draw: the normal printable ASCII characters, from space (32) to ~ (126)
static const int FIRST_CHARACTER = 32;
static const int LAST_CHARACTER = 126;
static const int CHARACTER_COUNT = LAST_CHARACTER - FIRST_CHARACTER + 1;

// Where one letter is in a font picture, and how wide it is
struct GlyphInfo
{
	int x = 0;            // Top left of the letter's box in the font picture, in pixels
	int y = 0;
	int boxWidth = 0;     // Size of the letter's box in the picture (the letter plus some padding all round)
	int boxHeight = 0;
	int advance = 0;      // How far to move along after drawing this letter
	int overhangLeft = 0; // How far the letter sticks out to the left of where it starts (e.g. the tail of a j)
};

// A TTF font drawn into a texture at one size.
// Windows (GDI) draws each letter once at start up, white on black, and we copy that into a texture.
// To draw text we then draw one quad per letter, showing just that letter's part of the texture.
class FontAtlas
{
public:
	int fontSize = 0;        // Pixel height the font was drawn at
	int lineHeight = 0;      // Height of a line of text in pixels
	int atlasWidth = 0;
	int atlasHeight = 0;
	GlyphInfo glyphs[CHARACTER_COUNT];
	Texture texture;

	// One matrix per letter to draw this frame. Drawn with instancing, one draw call per font size.
	InstanceBuffer letterBuffer;
	std::vector<Matrix> letters;

	// faceName is the font's family name, as Windows knows it (e.g. "Space Grotesk")
	void create(Core* core, std::string faceName, int size);
};

// Draws text on top of the game (for the timer, countdown, results and menus), white with a black outline,
// and flat coloured panels (rectangles) to go behind it.
//
// Each frame: call addText and addPanel as many times as needed, then draw() once.
// All the panels are drawn first, so text always goes on top of them.
class Hud
{
public:
	// The font file is loaded and drawn at a few sizes. Text asked for at another size uses the closest one, scaled.
	// screenWidth and screenHeight are the render resolution, so positions can be given in pixels.
	void init(Core* core, PSOManager* psos, ShaderManager* shaders, int screenWidth, int screenHeight,
		std::string fontFile, std::string faceName);

	// Text with its top left corner at (x, y) pixels. size is the font size in pixels.
	void addText(std::string text, float x, float y, float size);

	// Text centred left to right on centreX
	void addTextCentred(std::string text, float centreX, float y, float size);

	// How wide some text will be, in pixels
	float getTextWidth(std::string text, float size);

	// A filled rectangle with its top left corner at (x, y) pixels.
	// The colour is red, green, blue and alpha (how solid it is), each from 0 to 1.
	void addPanel(float x, float y, float panelWidth, float panelHeight, float r, float g, float b, float a);

	// Draws all the text, then empties the lists ready for the next frame
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders);

private:
	Mesh quad;
	std::vector<FontAtlas*> fonts;

	// The panels to draw this frame. All drawn in one instanced draw call, each with its own colour.
	InstanceBuffer panelBuffer;
	std::vector<Matrix> panels;
	int width = 1920;
	int height = 1080;

	// The loaded font size closest to the size asked for
	FontAtlas* findFont(float size);

	// Makes the matrix that puts the 0-1 quad at a rectangle given in pixels
	Matrix makeSquare(float x, float y, float squareWidth, float squareHeight);
};
