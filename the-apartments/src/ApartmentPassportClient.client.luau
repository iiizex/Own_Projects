local GuiService = game:GetService("GuiService")
local Players = game:GetService("Players")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local UserInputService = game:GetService("UserInputService")
local Workspace = game:GetService("Workspace")

local player = Players.LocalPlayer
local playerGui = player:WaitForChild("PlayerGui")
local Countries = require(ReplicatedStorage:WaitForChild("ApartmentPassportCountries"))
local remote = ReplicatedStorage:WaitForChild("ApartmentPassportRequest", 30)
local sync = ReplicatedStorage:WaitForChild("ApartmentPassportSync", 30)
if not remote or not sync then return end

local COLORS = {
	ink = Color3.fromHex("101D26"), panel = Color3.fromHex("172D38"), card = Color3.fromHex("213D49"),
	line = Color3.fromHex("34515D"), mint = Color3.fromHex("8FE2C8"), muted = Color3.fromHex("ACC5C9"),
	white = Color3.fromHex("F3F8F7"), dark = Color3.fromHex("122923"), amber = Color3.fromHex("FFD99A"),
}
local requestPending = false
local state
local discovered = {}
local cards = {}
local flagViews = {}
local avatarConnections = {}
local rewardRows = {}
local activeTab = "Countries"
local toastVersion = 0

local function node(class, parent, props)
	local item = Instance.new(class)
	for key, value in pairs(props) do item[key] = value end
	item.Parent = parent
	return item
end

local function corner(item, radius)
	node("UICorner", item, {CornerRadius = UDim.new(0, radius)})
end

local function panel(parent, name, pos, size, color)
	return node("Frame", parent, {Name = name, Position = pos, Size = size, BackgroundColor3 = color, BorderSizePixel = 0})
end

local function label(parent, name, text, pos, size, textSize, color, bold)
	return node("TextLabel", parent, {Name = name, Text = text, Position = pos, Size = size,
		BackgroundTransparency = 1, TextSize = textSize, TextColor3 = color, Font = bold and Enum.Font.GothamBold or Enum.Font.Gotham,
		TextXAlignment = Enum.TextXAlignment.Left, TextTruncate = Enum.TextTruncate.AtEnd})
end

local function button(parent, name, text, pos, size)
	local item = node("TextButton", parent, {Name = name, Text = text, Position = pos, Size = size,
		BackgroundColor3 = COLORS.card, TextColor3 = COLORS.white, TextSize = 14, Font = Enum.Font.GothamBold,
		BorderSizePixel = 0, Selectable = true, AutoButtonColor = true, Active = true})
	corner(item, 10)
	return item
end

local function flag(parent, pos, size, code)
	local holder = panel(parent, "Flag", pos, size, COLORS.card)
	Countries.Draw(holder, code)
	return holder
end

local gui = node("ScreenGui", playerGui, {Name = "ApartmentPassport", ResetOnSpawn = false, DisplayOrder = 120,
	ZIndexBehavior = Enum.ZIndexBehavior.Sibling, IgnoreGuiInset = false})
local open = button(gui, "OpenPassport", "Passport", UDim2.new(1, -14, 0, 12), UDim2.fromOffset(112, 40))
open.AnchorPoint = Vector2.new(1, 0)
open.BackgroundColor3 = COLORS.mint
open.TextColor3 = COLORS.dark

local shell = panel(gui, "PassportPanel", UDim2.fromScale(0.5, 0.53), UDim2.new(1, -24, 1, -114), COLORS.panel)
shell.AnchorPoint = Vector2.new(0.5, 0.5)
shell.Visible = false
corner(shell, 18)
node("UISizeConstraint", shell, {MaxSize = Vector2.new(620, 542)})
node("UIStroke", shell, {Color = COLORS.line, Thickness = 1})

label(shell, "Title", "Apartment Passport", UDim2.fromOffset(16, 12), UDim2.new(1, -74, 0, 31), 23, COLORS.white, true)
local summary = label(shell, "Summary", "Loading passport…", UDim2.fromOffset(16, 47), UDim2.new(1, -66, 0, 19), 13, COLORS.muted)
local close = button(shell, "ClosePassport", "×", UDim2.new(1, -13, 0, 13), UDim2.fromOffset(39, 39))
close.AnchorPoint = Vector2.new(1, 0)
close.TextSize = 23

local countriesTab = button(shell, "CountriesTab", "Countries", UDim2.fromOffset(14, 79), UDim2.new(0.5, -20, 0, 38))
local rewardsTab = button(shell, "RewardsTab", "Rewards", UDim2.new(0.5, 6, 0, 79), UDim2.new(0.5, -20, 0, 38))

local pages = {}
for _, title in ipairs({"Countries", "Rewards"}) do
	local page = panel(shell, title, UDim2.fromOffset(14, 128), UDim2.new(1, -28, 1, -143), COLORS.ink)
	corner(page, 12)
	pages[title] = page
end

local countryPage = pages.Countries
local countryInfo = label(countryPage, "CountryInfo", "Your flag is hidden", UDim2.fromOffset(10, 8), UDim2.new(1, -124, 0, 23), 13, COLORS.white, true)
label(countryPage, "IndexHint", "Tap a nearby flag to collect it.", UDim2.fromOffset(10, 34), UDim2.new(1, -20, 0, 19), 12, COLORS.muted)
local share = button(countryPage, "ShareFlag", "Show my flag", UDim2.new(1, -9, 0, 8), UDim2.fromOffset(106, 32))
share.AnchorPoint = Vector2.new(1, 0)
share.TextSize = 12

local list = node("ScrollingFrame", countryPage, {Name = "CountryIndex", Position = UDim2.fromOffset(8, 61),
	Size = UDim2.new(1, -16, 1, -69), CanvasSize = UDim2.fromOffset(0, 0), BackgroundTransparency = 1,
	BorderSizePixel = 0, ScrollingDirection = Enum.ScrollingDirection.Y, AutomaticCanvasSize = Enum.AutomaticSize.Y,
	ScrollBarThickness = 4, ScrollBarImageColor3 = COLORS.mint, SelectionGroup = true})
node("UIListLayout", list, {SortOrder = Enum.SortOrder.LayoutOrder, Padding = UDim.new(0, 5)})

for order, code in ipairs(Countries.Order) do
	local row = panel(list, code, UDim2.fromOffset(0, 0), UDim2.new(1, -7, 0, 39), COLORS.card)
	row.LayoutOrder = order
	corner(row, 7)
	local art = panel(row, "FlagArt", UDim2.fromOffset(8, 8), UDim2.fromOffset(34, 23), COLORS.panel)
	local name = label(row, "CountryName", Countries.Names[code], UDim2.fromOffset(51, 2), UDim2.new(1, -134, 1, -4), 13, COLORS.white, true)
	local status = label(row, "CollectionStatus", "Locked", UDim2.new(1, -75, 0, 1), UDim2.fromOffset(67, 36), 11, COLORS.muted, true)
	status.TextXAlignment = Enum.TextXAlignment.Right
	cards[code] = {art = art, status = status, name = name}
end

local rewardsPage = pages.Rewards
local resetLabel = label(rewardsPage, "Reset", "Resets at midnight UTC", UDim2.fromOffset(10, 8), UDim2.new(1, -20, 0, 23), 12, COLORS.muted)
local rewardsList = node("ScrollingFrame", rewardsPage, {Name = "RewardList", Position = UDim2.fromOffset(8, 39),
	Size = UDim2.new(1, -16, 1, -46), AutomaticCanvasSize = Enum.AutomaticSize.Y, CanvasSize = UDim2.fromOffset(0, 0),
	BorderSizePixel = 0, BackgroundTransparency = 1, ScrollingDirection = Enum.ScrollingDirection.Y,
	ScrollBarThickness = 4, ScrollBarImageColor3 = COLORS.mint, SelectionGroup = true})
node("UIListLayout", rewardsList, {SortOrder = Enum.SortOrder.LayoutOrder, Padding = UDim.new(0, 6)})

local toast = label(gui, "PassportToast", "", UDim2.new(0.5, 0, 0, 59), UDim2.new(1, -28, 0, 44), 14, COLORS.ink, true)
toast.AnchorPoint = Vector2.new(0.5, 0)
toast.BackgroundColor3 = COLORS.mint
toast.BackgroundTransparency = 0
toast.TextXAlignment = Enum.TextXAlignment.Center
toast.Visible = false
node("UISizeConstraint", toast, {MaxSize = Vector2.new(455, 44)})
corner(toast, 10)

local function notify(message, positive)
	toastVersion += 1
	local version = toastVersion
	toast.Text = message
	toast.BackgroundColor3 = positive and COLORS.mint or COLORS.amber
	toast.Visible = true
	task.delay(3.2, function() if toastVersion == version then toast.Visible = false end end)
end

local function setEnabled(control, enabled)
	control.Active = enabled
	control.Interactable = enabled
	control.Selectable = enabled
	control.AutoButtonColor = enabled
	control.BackgroundColor3 = enabled and COLORS.mint or COLORS.panel
	control.TextColor3 = enabled and COLORS.dark or COLORS.muted
end

local function showTab(name)
	activeTab = name
	for title, page in pairs(pages) do page.Visible = title == name end
	countriesTab.BackgroundColor3 = name == "Countries" and COLORS.mint or COLORS.card
	countriesTab.TextColor3 = name == "Countries" and COLORS.dark or COLORS.white
	rewardsTab.BackgroundColor3 = name == "Rewards" and COLORS.mint or COLORS.card
	rewardsTab.TextColor3 = name == "Rewards" and COLORS.dark or COLORS.white
end

local function setPanel(visible)
	shell.Visible = visible
	if UserInputService.PreferredInput == Enum.PreferredInput.Gamepad then
		GuiService.SelectedObject = visible and (activeTab == "Countries" and countriesTab or rewardsTab) or open
	end
end

local function countdown(seconds)
	seconds = math.max(0, math.floor(seconds))
	return string.format("%d:%02d", math.floor(seconds / 60), seconds % 60)
end

local function updateClock()
	if not state then return end
	local at = Workspace:GetServerTimeNow()
	local elapsed = math.max(0, math.floor(state.seconds + at - state.serverTime))
	local nextReset = math.floor(state.nextReset - at)
	resetLabel.Text = nextReset > 0
		and string.format("Resets in %dh %02dm (UTC)", math.floor(nextReset / 3600), math.floor(nextReset / 60) % 60)
		or "Refreshing your rewards…"
	for _, row in ipairs(rewardRows) do
		local reward = row.reward
		local ready = nextReset > 0 and not reward.claimed and elapsed >= reward.seconds and not requestPending
		row.claim.Text = reward.claimed and "Claimed" or (elapsed >= reward.seconds and "Claim" or countdown(reward.seconds - elapsed))
		setEnabled(row.claim, ready)
		if row.bar then row.bar.Size = UDim2.fromScale(math.min(1, elapsed / reward.seconds), 1) end
	end
end

local request

local function rebuildRewards()
	for _, row in ipairs(rewardRows) do row.frame:Destroy() end
	table.clear(rewardRows)
	local rewards = {{id = "daily", seconds = 0, claimed = state.dailyClaimed, points = state.dailyPoints}}
	for _, reward in ipairs(state.milestones) do table.insert(rewards, reward) end
	for order, reward in ipairs(rewards) do
		local row = panel(rewardsList, reward.id, UDim2.fromOffset(0, 0), UDim2.new(1, -7, 0, 58), COLORS.card)
		row.LayoutOrder = order
		corner(row, 8)
		local title = reward.seconds == 0 and "Daily reward" or string.format("%d minutes played", reward.seconds / 60)
		label(row, "Title", title, UDim2.fromOffset(10, 5), UDim2.new(1, -107, 0, 23), 14, COLORS.white, true)
		label(row, "Points", string.format("+%d Passport Points", reward.points), UDim2.fromOffset(10, 28), UDim2.new(1, -105, 0, 18), 11, COLORS.muted)
		local claim = button(row, "Claim_" .. reward.id, "Claim", UDim2.new(1, -8, 0, 12), UDim2.fromOffset(80, 32))
		claim.AnchorPoint = Vector2.new(1, 0)
		claim.Activated:Connect(function() request("claim", reward.id) end)
		local bar
		if reward.seconds > 0 then
			local track = panel(row, "Track", UDim2.fromOffset(10, 49), UDim2.new(1, -110, 0, 3), COLORS.line)
			bar = panel(track, "Progress", UDim2.fromOffset(0, 0), UDim2.fromScale(0, 1), COLORS.mint)
		end
		table.insert(rewardRows, {reward = reward, frame = row, claim = claim, bar = bar})
	end
end

local function refreshFlagButtons()
	for target, view in pairs(flagViews) do
		local collected = discovered[view.code]
		view.button.BackgroundColor3 = collected and COLORS.card or COLORS.ink
		view.button.Active = target ~= player and not collected
		view.button.Interactable = target ~= player and not collected
		view.button.Selectable = target ~= player and not collected
		view.caption.TextColor3 = collected and COLORS.mint or COLORS.white
	end
end

local function applyState(nextState)
	if type(nextState) ~= "table" then return end
	state = nextState
	local nextDiscovered = {}
	for _, code in ipairs(state.discovered) do nextDiscovered[code] = true end
	for code, card in pairs(cards) do
		local visible = nextDiscovered[code] == true
		if card.unlocked ~= visible then
			card.unlocked = visible
			card.art:ClearAllChildren()
			Countries.Draw(card.art, visible and code or nil)
			card.status.Text = visible and "Collected" or "Locked"
			card.status.TextColor3 = visible and COLORS.mint or COLORS.muted
			card.name.TextColor3 = visible and COLORS.white or COLORS.muted
		end
	end
	discovered = nextDiscovered
	summary.Text = string.format("%d / %d countries   •   %d Passport Points", #state.discovered, #Countries.Order, state.points)
	local countryName = Countries.Names[state.country]
	countryInfo.Text = countryName and (countryName .. (state.share and " · visible" or " · hidden")) or "Country unavailable"
	share.Text = state.share and "Hide my flag" or "Show my flag"
	setEnabled(share, countryName ~= nil and not requestPending)
	rebuildRewards()
	refreshFlagButtons()
	updateClock()
end

request = function(action, value, quiet)
	if requestPending then return end
	requestPending = true
	updateClock()
	task.spawn(function()
		local ok, response = pcall(remote.InvokeServer, remote, action, value)
		requestPending = false
		if not ok or type(response) ~= "table" then
			if not quiet then notify("Passport is temporarily unavailable.", false) end
			updateClock()
			return
		end
		if response.state then applyState(response.state) end
		if response.status == "Discovered" then
			notify("New country discovered · " .. Countries.Names[response.country], true)
		elseif response.status == "Claimed" then
			notify(string.format("+%d Passport Points", response.points), true)
		elseif response.status == "AlreadyDiscovered" then
			notify("That flag is already in your index.", false)
		elseif response.status == "AlreadyClaimed" then
			notify("You’ve already claimed this reward today.", false)
		elseif response.status == "Locked" then
			notify("Play a little longer to unlock this reward.", false)
		elseif response.message and not quiet then
			notify(response.message, false)
		end
		updateClock()
	end)
end

local function removeFlag(target)
	local view = flagViews[target]
	if view then view.gui:Destroy() flagViews[target] = nil end
end

local function attachFlag(target)
	local character = target.Character
	local head = character and character:FindFirstChild("Head")
	local code = target:GetAttribute("ApartmentPassportCountry")
	local current = flagViews[target]
	if current and current.code == code and current.gui.Adornee == head then return end
	removeFlag(target)
	if not head or not head:IsA("BasePart") or not Countries.Names[code] then return end
	local nameplate = node("BillboardGui", playerGui, {Name = "PassportFlag_" .. target.UserId, Adornee = head,
		Size = UDim2.fromOffset(152, 30), StudsOffset = Vector3.new(0, 3.1, 0), MaxDistance = 32, Active = true,
		AlwaysOnTop = false, LightInfluence = 0})
	local chip = button(nameplate, "DiscoverFlag", "", UDim2.fromOffset(0, 0), UDim2.fromScale(1, 1))
	corner(chip, 8)
	flag(chip, UDim2.fromOffset(5, 5), UDim2.fromOffset(29, 20), code)
	local caption = label(chip, "PlayerName", target.DisplayName, UDim2.fromOffset(41, 0), UDim2.new(1, -47, 1, 0), 12, COLORS.white, true)
	flagViews[target] = {gui = nameplate, button = chip, caption = caption, code = code}
	chip.Activated:Connect(function()
		if target ~= player and not discovered[code] then request("discover", target.UserId) end
	end)
	refreshFlagButtons()
end

local function watchAvatar(target)
	if avatarConnections[target] then return end
	local connections = {}
	avatarConnections[target] = connections
	local function onCharacter(character)
		removeFlag(target)
		task.spawn(function()
			character:WaitForChild("Head", 8)
			if avatarConnections[target] and target.Character == character then attachFlag(target) end
		end)
	end
	connections[1] = target:GetAttributeChangedSignal("ApartmentPassportCountry"):Connect(function() attachFlag(target) end)
	connections[2] = target.CharacterAdded:Connect(onCharacter)
	connections[3] = target.CharacterRemoving:Connect(function() removeFlag(target) end)
	if target.Character then onCharacter(target.Character) end
end

Players.PlayerAdded:Connect(watchAvatar)
Players.PlayerRemoving:Connect(function(target)
	for _, connection in ipairs(avatarConnections[target] or {}) do connection:Disconnect() end
	avatarConnections[target] = nil
	removeFlag(target)
end)
for _, target in ipairs(Players:GetPlayers()) do watchAvatar(target) end

open.Activated:Connect(function()
	setPanel(not shell.Visible)
	if shell.Visible then request("state", nil, true) end
end)
close.Activated:Connect(function() setPanel(false) end)
countriesTab.Activated:Connect(function() showTab("Countries") end)
rewardsTab.Activated:Connect(function() showTab("Rewards") end)
share.Activated:Connect(function()
	if state then request("share", not state.share) end
end)
sync.OnClientEvent:Connect(applyState)
showTab("Countries")
setEnabled(share, false)
request("state", nil, true)

task.spawn(function()
	while gui.Parent do
		task.wait(1)
		if shell.Visible then
			updateClock()
			if not state or Workspace:GetServerTimeNow() >= state.nextReset then request("state", nil, true) end
		end
	end
end)
