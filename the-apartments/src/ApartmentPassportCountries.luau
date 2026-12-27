local red = "CE2028"
local white = "FFFFFF"
local blue = "164384"
local green = "087546"
local gold = "F7C833"
local black = "181818"

local catalog = {
	AR = {"Argentina", "h", {"75AADB", white, "75AADB"}, "sun"},
	AT = {"Austria", "h", {red, white, red}},
	BD = {"Bangladesh", "h", {"006747"}, "bangladesh"},
	BE = {"Belgium", "v", {black, gold, red}},
	BG = {"Bulgaria", "h", {white, green, red}},
	BO = {"Bolivia", "h", {red, gold, green}},
	BR = {"Brazil", "h", {"009C3B"}, "brazil"},
	CA = {"Canada", "v", {red, white, red}, "canada"},
	CH = {"Switzerland", "h", {red}, "swiss"},
	CL = {"Chile", "h", {white, red}, "chile"},
	CN = {"China", "h", {"DE2910"}, "china"},
	CO = {"Colombia", "h", {gold, gold, blue, red}},
	CZ = {"Czechia", "h", {white, red}, "blueTriangle"},
	DE = {"Germany", "h", {black, red, gold}},
	DK = {"Denmark", "h", {"C60C30"}, "crossWhite"},
	DZ = {"Algeria", "v", {"006233", white}, "algeria"},
	EE = {"Estonia", "h", {"4891D9", black, white}},
	EG = {"Egypt", "h", {red, white, black}, "goldEmblem"},
	ES = {"Spain", "h", {red, gold, gold, red}},
	FI = {"Finland", "h", {white}, "crossBlue"},
	FR = {"France", "v", {"002395", white, "ED2939"}},
	GB = {"United Kingdom", "h", {"012169"}, "union"},
	GH = {"Ghana", "h", {red, gold, green}, "blackStar"},
	GR = {"Greece", "h", {blue, white, blue, white, blue, white, blue, white, blue}, "greece"},
	HU = {"Hungary", "h", {red, white, green}},
	ID = {"Indonesia", "h", {red, white}},
	IE = {"Ireland", "v", {"169B62", white, "FF883E"}},
	IN = {"India", "h", {"FF9933", white, "138808"}, "india"},
	IS = {"Iceland", "h", {blue}, "crossIceland"},
	IT = {"Italy", "v", {"009246", white, "CE2B37"}},
	JP = {"Japan", "h", {white}, "japan"},
	KR = {"South Korea", "h", {white}, "korea"},
	LT = {"Lithuania", "h", {gold, green, red}},
	LU = {"Luxembourg", "h", {red, white, "55B7E8"}},
	LV = {"Latvia", "h", {"9E3039", "9E3039", white, "9E3039", "9E3039"}},
	MA = {"Morocco", "h", {"C1272D"}, "morocco"},
	MC = {"Monaco", "h", {red, white}},
	MX = {"Mexico", "v", {green, white, red}, "mexico"},
	NG = {"Nigeria", "v", {"008753", white, "008753"}},
	NL = {"Netherlands", "h", {red, white, blue}},
	NO = {"Norway", "h", {"BA0C2F"}, "crossNorway"},
	PE = {"Peru", "v", {red, white, red}},
	PH = {"Philippines", "h", {blue, red}, "philippines"},
	PK = {"Pakistan", "h", {"01411C"}, "pakistan"},
	PL = {"Poland", "h", {white, red}},
	PT = {"Portugal", "v", {green, green, red, red, red}, "portugal"},
	RO = {"Romania", "v", {blue, gold, red}},
	SE = {"Sweden", "h", {"006AA7"}, "crossGold"},
	SG = {"Singapore", "h", {red, white}, "singapore"},
	TH = {"Thailand", "h", {red, white, blue, blue, white, red}},
	TN = {"Tunisia", "h", {"E70013"}, "tunisia"},
	TR = {"Türkiye", "h", {"E30A17"}, "turkey"},
	UA = {"Ukraine", "h", {"0057B7", "FFD700"}},
	US = {"United States", "h", {red, white, red, white, red, white, red, white, red, white, red, white, red}, "unitedStates"},
	UY = {"Uruguay", "h", {white, blue, white, blue, white, blue, white, blue, white}, "uruguay"},
	VN = {"Vietnam", "h", {"DA251D"}, "goldStar"},
	ZA = {"South Africa", "h", {red, blue}, "southAfrica"},
}

local countries = {Names = {}, Order = {}}
for code, entry in pairs(catalog) do
	countries.Names[code] = entry[1]
	table.insert(countries.Order, code)
end
table.sort(countries.Order, function(a, b)
	return countries.Names[a] < countries.Names[b]
end)

local function rect(parent, x, y, w, h, color)
	local frame = Instance.new("Frame")
	frame.Active = false
	frame.BorderSizePixel = 0
	frame.BackgroundColor3 = Color3.fromHex(color)
	frame.Position = UDim2.fromScale(x, y)
	frame.Size = UDim2.fromScale(w, h)
	frame.Parent = parent
	return frame
end

local function dot(parent, x, y, h, color)
	local circle = rect(parent, x - h / 3, y - h / 2, h * 2 / 3, h, color)
	local corner = Instance.new("UICorner")
	corner.CornerRadius = UDim.new(1, 0)
	corner.Parent = circle
end

local function symbol(parent, x, y, h, color, text)
	local glyph = Instance.new("TextLabel")
	glyph.BackgroundTransparency = 1
	glyph.Active = false
	glyph.AnchorPoint = Vector2.new(0.5, 0.5)
	glyph.Position = UDim2.fromScale(x, y)
	glyph.Size = UDim2.fromScale(h * 0.74, h)
	glyph.TextColor3 = Color3.fromHex(color)
	glyph.TextScaled = true
	glyph.Font = Enum.Font.GothamBold
	glyph.Text = text
	glyph.Parent = parent
end

local function line(parent, x, y, x2, y2, thickness, color)
	local dx, dy = x2 - x, y2 - y
	local stroke = rect(parent, (x + x2) / 2, (y + y2) / 2, math.sqrt(dx * dx + dy * dy / 2.25), thickness, color)
	stroke.AnchorPoint = Vector2.new(0.5, 0.5)
	stroke.Rotation = math.deg(math.atan2(dy, dx * 1.5))
end

local function triangle(parent, width, color)
	for i = 0, 11 do
		local y = i / 12
		local size = 1 - math.abs((y + 1 / 24) * 2 - 1)
		rect(parent, 0, y, width * size, 1 / 12 + 0.002, color)
	end
end

local function cross(parent, color, width, x)
	rect(parent, 0, 0.5 - width / 2, 1, width, color)
	rect(parent, x - width / 3, 0, width * 2 / 3, 1, color)
end

local function crescent(parent, x, y, size, front, back, opening)
	dot(parent, x, y, size, front)
	dot(parent, x + opening, y - size * 0.04, size * 0.79, back)
end

local emblems = {}
emblems.sun = function(f) dot(f, 0.5, 0.5, 0.23, gold) end
emblems.blackStar = function(f) symbol(f, 0.5, 0.5, 0.35, black, "★") end
emblems.goldStar = function(f) symbol(f, 0.5, 0.5, 0.62, gold, "★") end
emblems.goldEmblem = function(f) symbol(f, 0.5, 0.51, 0.27, "997328", "✦") end
emblems.bangladesh = function(f) dot(f, 0.45, 0.5, 0.62, "F42A41") end
emblems.japan = function(f) dot(f, 0.5, 0.5, 0.58, "BC002D") end
emblems.india = function(f) symbol(f, 0.5, 0.5, 0.32, "000080", "✺") end
emblems.mexico = function(f) symbol(f, 0.5, 0.51, 0.33, "7F542A", "✦") end
emblems.portugal = function(f) dot(f, 0.4, 0.5, 0.43, gold) symbol(f, 0.4, 0.5, 0.26, red, "✦") end
emblems.canada = function(f)
	rect(f, 0.25, 0, 0.5, 1, white)
	symbol(f, 0.5, 0.5, 0.64, red, "🍁")
end
emblems.swiss = function(f)
	rect(f, 0.31, 0.39, 0.38, 0.22, white)
	rect(f, 0.425, 0.22, 0.15, 0.56, white)
end
emblems.chile = function(f)
	rect(f, 0, 0, 0.33, 0.5, blue)
	symbol(f, 0.165, 0.25, 0.42, white, "★")
end
emblems.china = function(f)
	symbol(f, 0.15, 0.27, 0.43, gold, "★")
	for _, p in ipairs({{0.27, 0.12}, {0.33, 0.22}, {0.33, 0.35}, {0.26, 0.43}}) do
		symbol(f, p[1], p[2], 0.16, gold, "★")
	end
end
emblems.blueTriangle = function(f) triangle(f, 0.49, blue) end
emblems.crossWhite = function(f) cross(f, white, 0.14, 0.37) end
emblems.crossBlue = function(f) cross(f, blue, 0.18, 0.37) end
emblems.crossGold = function(f) cross(f, gold, 0.16, 0.37) end
emblems.crossNorway = function(f) cross(f, white, 0.22, 0.37) cross(f, blue, 0.11, 0.37) end
emblems.crossIceland = function(f) cross(f, white, 0.22, 0.37) cross(f, red, 0.11, 0.37) end
emblems.union = function(f)
	line(f, 0, 0, 1, 1, 0.23, white) line(f, 0, 1, 1, 0, 0.23, white)
	line(f, 0, 0, 1, 1, 0.08, red) line(f, 0, 1, 1, 0, 0.08, red)
	cross(f, white, 0.31, 0.5) cross(f, red, 0.18, 0.5)
end
emblems.greece = function(f)
	rect(f, 0, 0, 0.36, 0.56, blue)
	rect(f, 0, 0.22, 0.36, 0.11, white)
	rect(f, 0.145, 0, 0.073, 0.56, white)
end
emblems.morocco = function(f)
	local points = {}
	for i = 0, 4 do
		local angle = i * math.pi * 2 / 5 - math.pi / 2
		points[i] = Vector2.new(0.5 + math.cos(angle) * 0.148, 0.51 + math.sin(angle) * 0.222)
	end
	for i = 0, 4 do
		local a, b = points[i], points[(i + 2) % 5]
		line(f, a.X, a.Y, b.X, b.Y, 0.035, "006233")
	end
end
emblems.brazil = function(f)
	local diamond = rect(f, 0.24, 0.24, 0.52, 0.52, "FFDF00")
	diamond.Rotation = 45
	dot(f, 0.5, 0.5, 0.49, "002776")
	local band = rect(f, 0.365, 0.455, 0.27, 0.07, white)
	band.Rotation = 14
end
emblems.korea = function(f)
	dot(f, 0.50, 0.50, 0.48, blue)
	dot(f, 0.49, 0.45, 0.33, red)
	for _, p in ipairs({{0.18,0.2},{0.82,0.2},{0.18,0.74},{0.82,0.74}}) do
		for i = 0, 2 do
			local bar = rect(f, p[1] - 0.08, p[2] + i * 0.055, 0.16, 0.03, black)
			bar.Rotation = p[1] < 0.5 and -30 or 30
		end
	end
end
emblems.algeria = function(f)
	symbol(f, 0.50, 0.49, 0.61, red, "☾") symbol(f, 0.56, 0.49, 0.27, red, "★")
end
emblems.pakistan = function(f)
	rect(f, 0, 0, 0.23, 1, white)
	crescent(f, 0.58, 0.54, 0.55, white, "01411C", 0.08)
	symbol(f, 0.73, 0.34, 0.3, white, "★")
end
emblems.singapore = function(f)
	crescent(f, 0.18, 0.24, 0.38, white, red, 0.055)
	for _, p in ipairs({{0.28,0.13},{0.35,0.19},{0.32,0.31},{0.24,0.31},{0.21,0.19}}) do
		symbol(f, p[1], p[2], 0.12, white, "★")
	end
end
emblems.tunisia = function(f)
	dot(f, 0.5, 0.5, 0.62, white)
	crescent(f, 0.48, 0.5, 0.43, red, white, 0.067)
	symbol(f, 0.56, 0.5, 0.25, red, "★")
end
emblems.turkey = function(f)
	crescent(f, 0.43, 0.5, 0.60, white, "E30A17", 0.092)
	symbol(f, 0.59, 0.5, 0.34, white, "★")
end
emblems.philippines = function(f)
	triangle(f, 0.48, white)
	symbol(f, 0.18, 0.5, 0.33, gold, "✺")
end
emblems.unitedStates = function(f)
	rect(f, 0, 0, 0.41, 7 / 13, "3C3B6E")
	for row = 1, 5 do
		for column = 1, 6 do
			dot(f, column * 0.058, row * 0.088, 0.027, white)
		end
	end
end
emblems.uruguay = function(f)
	rect(f, 0, 0, 0.41, 5 / 9, white)
	symbol(f, 0.205, 0.273, 0.43, gold, "✺")
end
emblems.southAfrica = function(f)
	rect(f, 0, 0.32, 1, 0.36, white)
	rect(f, 0, 0.39, 1, 0.22, green)
	triangle(f, 0.55, green) triangle(f, 0.38, gold) triangle(f, 0.31, black)
end

function countries.Draw(parent, code)
	local entry = catalog[code]
	parent.ClipsDescendants = true
	parent.BackgroundColor3 = Color3.fromHex("273945")
	parent.BorderSizePixel = 0
	if not entry then
		symbol(parent, 0.5, 0.5, 0.62, "AEC8CA", "?")
		return
	end

	local colors = entry[3]
	for i, color in ipairs(colors) do
		local fraction = 1 / #colors
		if entry[2] == "v" then
			rect(parent, (i - 1) * fraction, 0, fraction + 0.002, 1, color)
		else
			rect(parent, 0, (i - 1) * fraction, 1, fraction + 0.002, color)
		end
	end
	if entry[4] then emblems[entry[4]](parent) end
end

return countries
