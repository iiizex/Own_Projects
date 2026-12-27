local DataStoreService = game:GetService("DataStoreService")
local HttpService = game:GetService("HttpService")
local LocalizationService = game:GetService("LocalizationService")
local Players = game:GetService("Players")
local ReplicatedStorage = game:GetService("ReplicatedStorage")
local RunService = game:GetService("RunService")
local Workspace = game:GetService("Workspace")

local Countries = require(ReplicatedStorage:WaitForChild("ApartmentPassportCountries"))
local Rules = require(script.Parent:WaitForChild("ApartmentPassportRules"))
local isStudio = RunService:IsStudio()
local store = if isStudio then nil else DataStoreService:GetDataStore("ApartmentPassport_v1")
local memory = {}
local sessions = {}
local flagAttribute = "ApartmentPassportCountry"
local unavailable = "Passport data is unavailable. Please try again shortly."

local remote = Instance.new("RemoteFunction")
remote.Name = "ApartmentPassportRequest"
local sync = Instance.new("RemoteEvent")
sync.Name = "ApartmentPassportSync"

local function now()
	return math.floor(Workspace:GetServerTimeNow())
end

local function update(userId, transform)
	local key = "User_" .. userId
	if isStudio then
		local value = transform(memory[key])
		if value then memory[key] = value end
		return true, value
	end
	return pcall(function()
		return store:UpdateAsync(key, function(previous)
			local value = transform(previous)
			if value == nil then return nil end
			return value, {userId}
		end)
	end)
end

local function snapshot(session)
	if not session or not session.profile then return nil end
	local stamp = now()
	local profile = Rules.Normalize(session.profile, Rules.Day(stamp), Countries.Names)
	Rules.RecordTime(profile, Rules.SessionSeconds(session.joinedAt, stamp))
	local discovered = {}
	local claims = {}
	for _, code in ipairs(Countries.Order) do
		if profile.discovered[code] then table.insert(discovered, code) end
	end
	for _, milestone in ipairs(Rules.Milestones) do
		table.insert(claims, {
			id = milestone.id, seconds = milestone.seconds, points = milestone.points,
			claimed = profile.claimed[milestone.id] == true,
		})
	end
	return {
		points = profile.points, share = profile.share, country = session.country or "",
		discovered = discovered, dailyClaimed = profile.dailyClaimed, dailyPoints = Rules.DailyPoints,
		seconds = profile.seconds, serverTime = stamp, nextReset = (profile.day + 1) * Rules.SecondsPerDay,
		milestones = claims,
	}
end

local function publishFlag(player, session)
	local code = session.profile and session.profile.share and session.country or nil
	player:SetAttribute(flagAttribute, code)
end

local function commit(player, session, apply)
	if not session.profile or session.busy then return false, "Busy" end
	session.busy = true
	local stamp = now()
	local day = Rules.Day(stamp)
	local seconds = Rules.SessionSeconds(session.joinedAt, stamp)
	local outcome, amount = "Saved", 0
	local ok, value = update(player.UserId, function(previous)
		outcome, amount = "Saved", 0
		if type(previous) ~= "table" or previous.session ~= session.id then return nil end
		local profile = Rules.Normalize(previous, day, Countries.Names)
		Rules.RecordTime(profile, seconds)
		if apply then outcome, amount = apply(profile) end
		return profile
	end)
	session.busy = false
	if not ok or not value then return false, "Unavailable" end
	session.profile = value
	return true, outcome, amount
end

local function loadPlayer(player)
	if sessions[player] then return end
	local session = { id = HttpService:GenerateGUID(false), joinedAt = now(), lastRequest = 0, busy = false }
	sessions[player] = session
	task.spawn(function()
		if isStudio then
			session.country = if player.UserId == -2 then "FR" else "MA"
		else
			local ok, code = pcall(LocalizationService.GetCountryRegionForPlayerAsync, LocalizationService, player)
			if ok and Countries.Names[code] then session.country = code end
		end
		if sessions[player] == session then
			publishFlag(player, session)
			if session.profile then sync:FireClient(player, snapshot(session)) end
		end
	end)
	for attempt = 1, 3 do
		if sessions[player] ~= session then return end
		local day = Rules.Day(now())
		local ok, profile = update(player.UserId, function(previous)
			local value = Rules.Normalize(previous, day, Countries.Names)
			value.session = session.id
			value.sessionSeconds = 0
			return value
		end)
		if ok and profile then
			if sessions[player] ~= session then return end
			session.profile = profile
			publishFlag(player, session)
			sync:FireClient(player, snapshot(session))
			return
		end
		if attempt < 3 then task.wait(attempt * 1.5) end
	end
	warn("Apartment Passport could not load player data")
end

local function nearbyCountry(player, userId)
	if type(userId) ~= "number" or userId ~= math.floor(userId) or math.abs(userId) > 2 ^ 53 or userId == player.UserId then return nil end
	local target = Players:GetPlayerByUserId(userId)
	local targetSession = target and sessions[target]
	if not targetSession or not targetSession.profile or not targetSession.profile.share or not targetSession.country then return nil end
	local origin = player.Character and player.Character:FindFirstChild("HumanoidRootPart")
	local destination = target.Character and target.Character:FindFirstChild("HumanoidRootPart")
	local ownHumanoid = player.Character and player.Character:FindFirstChildOfClass("Humanoid")
	local targetHumanoid = target.Character and target.Character:FindFirstChildOfClass("Humanoid")
	if not origin or not destination or not ownHumanoid or not targetHumanoid
		or ownHumanoid.Health <= 0 or targetHumanoid.Health <= 0
		or not origin:IsA("BasePart") or not destination:IsA("BasePart")
		or (origin.Position - destination.Position).Magnitude > Rules.DiscoverDistance then return nil end
	return targetSession.country
end

remote.OnServerInvoke = function(player, action, value)
	local session = sessions[player]
	if not session or not session.profile or session.leaving then
		return {status = "Unavailable", message = unavailable}
	end
	local stamp = os.clock()
	if stamp - session.lastRequest < 0.45 then return {status = "Busy", message = "Try again in a moment."} end
	session.lastRequest = stamp
	if action == "state" then return {status = "Ready", state = snapshot(session)} end

	local apply, code
	if action == "share" and type(value) == "boolean" then
		if value and not session.country then return {status = "Unavailable", message = "Your Roblox country could not be assigned a flag.", state = snapshot(session)} end
		apply = function(profile)
			profile.share = value
			return "Shared"
		end
	elseif action == "discover" then
		code = nearbyCountry(player, value)
		if not code then return {status = "Invalid", message = "Move closer to a player sharing their flag.", state = snapshot(session)} end
		apply = function(profile) return Rules.Discover(profile, code) end
	elseif action == "claim" and type(value) == "string" and #value <= 10 then
		apply = function(profile) return Rules.Claim(profile, value) end
	else
		return {status = "Invalid", state = snapshot(session)}
	end

	local ok, status, amount = commit(player, session, apply)
	if ok and action == "share" and sessions[player] == session then publishFlag(player, session) end
	return {status = status, country = code, points = amount, state = snapshot(session), message = not ok and status == "Unavailable" and unavailable or nil}
end

local function saveAndRemove(player)
	local session = sessions[player]
	if not session or session.leaving then return end
	session.leaving = true
	local untilTime = os.clock() + 8
	while session.busy and os.clock() < untilTime do task.wait(0.1) end
	if session.profile then
		local ok = commit(player, session)
		if not ok then warn("Apartment Passport final save did not complete") end
	end
	sessions[player] = nil
end

remote.Parent = ReplicatedStorage
sync.Parent = ReplicatedStorage
Players.PlayerAdded:Connect(loadPlayer)
Players.PlayerRemoving:Connect(saveAndRemove)
for _, player in ipairs(Players:GetPlayers()) do task.spawn(loadPlayer, player) end

task.spawn(function()
	while task.wait(60) do
		for player, session in pairs(sessions) do
			if session.profile and not session.leaving and not session.busy then task.spawn(commit, player, session) end
		end
	end
end)

game:BindToClose(function()
	local closing = {}
	for player in pairs(sessions) do table.insert(closing, player) end
	for _, player in ipairs(closing) do task.spawn(saveAndRemove, player) end
	local untilTime = os.clock() + 12
	while next(sessions) and os.clock() < untilTime do task.wait(0.1) end
end)
