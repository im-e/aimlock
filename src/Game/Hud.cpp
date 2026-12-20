#include "Game/Hud.h"
#include <cmath>

// Most letters that can be drawn in one frame (for each font size)
static const int MAX_SQUARES = 1024;

// The font sizes drawn at start up. Text is clearest at exactly one of these sizes.
static const int FONT_SIZES[4] = { 40, 72, 120, 240 };

// Width of each font picture. Letters go along a row until it is full, then start a new row.
static const int ATLAS_WIDTH = 2048;

// Empty pixels all round each letter. This leaves room for the outline, stops parts of a letter that
// stick out (like the tail of a j) being cut off, and stops the texture filtering picking up the next letter.
static const int PADDING = 14;

// How thick the outline is, compared to the font size (e.g. 72 / 24 = 3 pixels)
static const float OUTLINE_PER_FONT_SIZE = 1.0f / 24.0f;

// ---------------------------------------------------------------
// FontAtlas
// ---------------------------------------------------------------

void FontAtlas::create(Core* core, std::string faceName, int size)
{
	fontSize = size;

	// A Windows drawing surface, with the font picked into it. Negative height means "letters this many pixels tall".
	// ANTIALIASED_QUALITY gives smooth grey edges (not ClearType's coloured ones).
	HDC dc = CreateCompatibleDC(NULL);
	HFONT font = CreateFontA(-size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_TT_PRECIS,
		CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, faceName.c_str());
	HGDIOBJ oldFont = SelectObject(dc, font);

	TEXTMETRICA metrics;
	GetTextMetricsA(dc, &metrics);
	lineHeight = metrics.tmHeight;

	// First work out where every letter goes in the picture
	int x = 0;
	int y = 0;
	for (int i = 0; i < CHARACTER_COUNT; i++)
	{
		int letterWidth = 0;
		GetCharWidth32A(dc, FIRST_CHARACTER + i, FIRST_CHARACTER + i, &letterWidth);

		// Some letters stick out past their width, e.g. the tail of a j goes back under the letter before it.
		// At big sizes this is more than the padding, so it spilled into the next letter's box in the picture
		// and showed up as a thin line under that letter. Make the box wide enough to hold the whole letter.
		// A is the gap before the letter and C the gap after it. A negative gap means the letter sticks out.
		ABC abc = {};
		int overhangLeft = 0;
		int overhangRight = 0;
		if (GetCharABCWidthsA(dc, FIRST_CHARACTER + i, FIRST_CHARACTER + i, &abc))
		{
			if (abc.abcA < 0)
			{
				overhangLeft = -abc.abcA;
			}
			if (abc.abcC < 0)
			{
				overhangRight = -abc.abcC;
			}
		}

		int boxWidth = letterWidth + overhangLeft + overhangRight + PADDING * 2;
		int boxHeight = lineHeight + PADDING * 2;
		if (x + boxWidth > ATLAS_WIDTH)
		{
			// No room left on this row, start the next one
			x = 0;
			y += boxHeight;
		}

		glyphs[i].x = x;
		glyphs[i].y = y;
		glyphs[i].boxWidth = boxWidth;
		glyphs[i].boxHeight = boxHeight;
		glyphs[i].advance = letterWidth;
		glyphs[i].overhangLeft = overhangLeft;
		x += boxWidth;
	}
	atlasWidth = ATLAS_WIDTH;
	atlasHeight = y + lineHeight + PADDING * 2;

	// A picture for Windows to draw into. Negative height makes row 0 the top row, like our textures.
	BITMAPINFO bitmapInfo = {};
	bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bitmapInfo.bmiHeader.biWidth = atlasWidth;
	bitmapInfo.bmiHeader.biHeight = -atlasHeight;
	bitmapInfo.bmiHeader.biPlanes = 1;
	bitmapInfo.bmiHeader.biBitCount = 32;
	bitmapInfo.bmiHeader.biCompression = BI_RGB;
	unsigned char* pixels = nullptr;
	HBITMAP bitmap = CreateDIBSection(dc, &bitmapInfo, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
	HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
	memset(pixels, 0, atlasWidth * atlasHeight * 4); // All black

	// Draw every letter in white
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, RGB(255, 255, 255));
	for (int i = 0; i < CHARACTER_COUNT; i++)
	{
		char letter = (char)(FIRST_CHARACTER + i);
		// Moved right by the overhang so the part that sticks out to the left is still inside the box
		TextOutA(dc, glyphs[i].x + PADDING + glyphs[i].overhangLeft, glyphs[i].y + PADDING, &letter, 1);
	}
	GdiFlush(); // Make sure Windows has finished drawing before we read the pixels

	// Copy into our own texture: white everywhere, and how bright Windows drew each pixel becomes the alpha.
	// So the letters are solid and everything around them is see-through.
	unsigned char* texels = new unsigned char[atlasWidth * atlasHeight * 4];
	for (int i = 0; i < atlasWidth * atlasHeight; i++)
	{
		texels[i * 4 + 0] = 255;
		texels[i * 4 + 1] = 255;
		texels[i * 4 + 2] = 255;
		texels[i * 4 + 3] = pixels[i * 4]; // The letters are grey, so any one of the colours will do
	}
	// No mipmaps: the text shader finds the outline by reading neighbouring texels of the full size picture
	texture.useMipmaps = false;
	texture.init(core, atlasWidth, atlasHeight, 4, texels);
	delete[] texels;

	// Tidy up the Windows objects
	SelectObject(dc, oldBitmap);
	SelectObject(dc, oldFont);
	DeleteObject(bitmap);
	DeleteObject(font);
	DeleteDC(dc);

	letterBuffer.init(core, MAX_SQUARES);
}

// ---------------------------------------------------------------
// Hud
// ---------------------------------------------------------------

void Hud::init(Core* core, PSOManager* psos, ShaderManager* shaders, int screenWidth, int screenHeight,
	std::string fontFile, std::string faceName)
{
	width = screenWidth;
	height = screenHeight;

	// A 1 x 1 square from (0, 0) to (1, 1). Each copy gets scaled and moved to where it should be.
	Vec3 normal(0.0f, 0.0f, -1.0f);
	std::vector<STATIC_VERTEX> vertices;
	vertices.push_back(addVertex(Vec3(0.0f, 0.0f, 0.0f), normal, 0.0f, 0.0f));
	vertices.push_back(addVertex(Vec3(1.0f, 0.0f, 0.0f), normal, 1.0f, 0.0f));
	vertices.push_back(addVertex(Vec3(0.0f, 1.0f, 0.0f), normal, 0.0f, 1.0f));
	vertices.push_back(addVertex(Vec3(1.0f, 1.0f, 0.0f), normal, 1.0f, 1.0f));
	std::vector<unsigned int> indices;
	indices.push_back(0); indices.push_back(1); indices.push_back(2);
	indices.push_back(1); indices.push_back(3); indices.push_back(2);
	quad.init(core, vertices, indices);

	// Let Windows use the font file without installing it (FR_PRIVATE: only this program can see it)
	if (AddFontResourceExA(fontFile.c_str(), FR_PRIVATE, 0) == 0)
	{
		OutputDebugStringA(("Font not found: " + fontFile + "\n").c_str());
	}
	for (int i = 0; i < 4; i++)
	{
		FontAtlas* font = new FontAtlas();
		font->create(core, faceName, FONT_SIZES[i]);
		fonts.push_back(font);
	}

	// Letters take their shape from the font texture. Alpha blending on and depth test off, like the crosshair.
	shaders->load(core, "HudText", "resources/shaders/HudVS.hlsl", "resources/shaders/HudTextPS.hlsl");
	psos->createPSO(core, "HudText", shaders->find("HudText")->vertexShader,
		shaders->find("HudText")->pixelShader, InstanceBuffer::getLayout(), true, false);

	// Panels use the same square and vertex shader, with a pixel shader that just fills them with their colour
	panelBuffer.init(core, MAX_SQUARES);
	shaders->load(core, "HudPanel", "resources/shaders/HudVS.hlsl", "resources/shaders/HudPanelPS.hlsl");
	psos->createPSO(core, "HudPanel", shaders->find("HudPanel")->vertexShader,
		shaders->find("HudPanel")->pixelShader, InstanceBuffer::getLayout(), true, false);
}

Matrix Hud::makeSquare(float x, float y, float squareWidth, float squareHeight)
{
	// Turn pixels into screen space: x goes from -1 (left) to 1 (right), y from 1 (top) to -1 (bottom).
	// The height is negative because going down the screen in pixels is going down in screen space.
	float screenX = x / (float)width * 2.0f - 1.0f;
	float screenY = 1.0f - y / (float)height * 2.0f;
	float screenWidth = squareWidth / (float)width * 2.0f;
	float screenHeight = -squareHeight / (float)height * 2.0f;

	return Matrix::translation(Vec3(screenX, screenY, 0.0f)).mul(Matrix::scaling(Vec3(screenWidth, screenHeight, 1.0f)));
}

FontAtlas* Hud::findFont(float size)
{
	FontAtlas* closest = fonts[0];
	for (int i = 1; i < fonts.size(); i++)
	{
		if (fabsf(fonts[i]->fontSize - size) < fabsf(closest->fontSize - size))
		{
			closest = fonts[i];
		}
	}
	return closest;
}

void Hud::addText(std::string text, float x, float y, float size)
{
	FontAtlas* font = findFont(size);
	float scale = size / (float)font->fontSize; // 1 if the text is exactly the size the font was drawn at

	// Start on a whole pixel so text at its real size stays sharp
	float penX = floorf(x);
	float penY = floorf(y);

	for (int i = 0; i < text.size(); i++)
	{
		int index = (unsigned char)text[i] - FIRST_CHARACTER;
		if (index < 0 || index >= CHARACTER_COUNT)
		{
			continue; // A letter the font picture doesn't have
		}
		GlyphInfo& glyph = font->glyphs[index];

		// The letter's box, moved up and left by the padding (and left by any overhang) because that is how far
		// into its box the letter was drawn
		float boxX = penX - (PADDING + glyph.overhangLeft) * scale;
		float boxY = penY - PADDING * scale;
		Matrix matrix = makeSquare(boxX, boxY, glyph.boxWidth * scale, glyph.boxHeight * scale);

		// The HUD only needs x and y, so the third row of the matrix is spare. Use it to tell the
		// shader which part of the font picture to show: (left, top, width, height), from 0 to 1.
		matrix.m[8] = (float)glyph.x / (float)font->atlasWidth;
		matrix.m[9] = (float)glyph.y / (float)font->atlasHeight;
		matrix.m[10] = (float)glyph.boxWidth / (float)font->atlasWidth;
		matrix.m[11] = (float)glyph.boxHeight / (float)font->atlasHeight;

		font->letters.push_back(matrix);
		penX += glyph.advance * scale;
	}
}

float Hud::getTextWidth(std::string text, float size)
{
	FontAtlas* font = findFont(size);
	float scale = size / (float)font->fontSize;

	float total = 0.0f;
	for (int i = 0; i < text.size(); i++)
	{
		int index = (unsigned char)text[i] - FIRST_CHARACTER;
		if (index >= 0 && index < CHARACTER_COUNT)
		{
			total += font->glyphs[index].advance * scale;
		}
	}
	return total;
}

void Hud::addTextCentred(std::string text, float centreX, float y, float size)
{
	float textWidth = getTextWidth(text, size);
	addText(text, centreX - textWidth / 2.0f, y, size);
}

void Hud::addPanel(float x, float y, float panelWidth, float panelHeight, float r, float g, float b, float a)
{
	Matrix matrix = makeSquare(x, y, panelWidth, panelHeight);

	// Like the letters, the spare third row of the matrix carries extra information to the shader.
	// For a panel it is the colour.
	matrix.m[8] = r;
	matrix.m[9] = g;
	matrix.m[10] = b;
	matrix.m[11] = a;
	panels.push_back(matrix);
}

void Hud::draw(Core* core, PSOManager* psos, ShaderManager* shaders)
{
	// Panels first, so the text is drawn on top of them
	if (panels.size() > 0)
	{
		panelBuffer.update(core, panels);
		shaders->apply(core, "HudPanel");
		psos->bind(core, "HudPanel");
		panelBuffer.draw(core, &quad);
		panels.clear();
	}

	// White text with a black outline. One draw call for each font size, because each has its own texture.
	float textColour[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	for (int i = 0; i < fonts.size(); i++)
	{
		FontAtlas* font = fonts[i];
		if (font->letters.size() == 0)
		{
			continue;
		}
		font->letterBuffer.update(core, font->letters);

		// The shader needs the size of one pixel of the font picture (0 to 1 across), to look round each
		// pixel for the edge of a letter, and how many of those pixels thick the outline should be
		float texelSize[2] = { 1.0f / (float)font->atlasWidth, 1.0f / (float)font->atlasHeight };
		float outlineWidth = font->fontSize * OUTLINE_PER_FONT_SIZE;
		shaders->updateConstantPS("HudText", "hudBuffer", "colour", textColour);
		shaders->updateConstantPS("HudText", "hudBuffer", "texelSize", texelSize);
		shaders->updateConstantPS("HudText", "hudBuffer", "outlineWidth", &outlineWidth);
		shaders->apply(core, "HudText");
		psos->bind(core, "HudText");
		shaders->updateTexturePS(core, "HudText", "tex", font->texture.heapOffset);
		font->letterBuffer.draw(core, &quad);
		font->letters.clear();
	}
}
