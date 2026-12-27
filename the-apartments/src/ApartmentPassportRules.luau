local Rules = {}
Rules.SecondsPerDay = 86400
Rules.DailyPoints = 100
Rules.DiscoverDistance = 32
Rules.Milestones = {
	{ id = "five", seconds = 300, points = 25 },
	{ id = "fifteen", seconds = 900, points = 75 },
	{ id = "thirty", seconds = 1800, points = 150 },
}

function Rules.Day(now)
	return math.floor(now / Rules.SecondsPerDay)
end

function Rules.Normalize(raw, day, names)
	raw = type(raw) == "table" and raw or {}
	local sameDay = raw.day == day
	local profile = {
		day = day,
		seconds = sameDay and math.clamp(tonumber(raw.seconds) or 0, 0, Rules.SecondsPerDay) or 0,
		share = raw.share == true,
		points = math.max(0, tonumber(raw.points) or 0),
		dailyClaimed = sameDay and raw.dailyClaimed == true,
		claimed = {},
		discovered = {},
		session = type(raw.session) == "string" and raw.session or "",
		sessionSeconds = sameDay and math.clamp(tonumber(raw.sessionSeconds) or 0, 0, Rules.SecondsPerDay) or 0,
	}
	if type(raw.discovered) == "table" then
		for code, value in pairs(raw.discovered) do
			if names[code] and value == true then profile.discovered[code] = true end
		end
	end
	if sameDay and type(raw.claimed) == "table" then
		for _, milestone in ipairs(Rules.Milestones) do
			if raw.claimed[milestone.id] == true then profile.claimed[milestone.id] = true end
		end
	end
	return profile
end

function Rules.SessionSeconds(joinedAt, now)
	local dayStart = Rules.Day(now) * Rules.SecondsPerDay
	return math.max(0, now - math.max(joinedAt, dayStart))
end

function Rules.RecordTime(profile, seconds)
	if seconds > profile.sessionSeconds then
		profile.seconds = math.min(Rules.SecondsPerDay, profile.seconds + seconds - profile.sessionSeconds)
		profile.sessionSeconds = seconds
	end
end

function Rules.Discover(profile, code)
	if profile.discovered[code] then return "AlreadyDiscovered" end
	profile.discovered[code] = true
	return "Discovered"
end

function Rules.Claim(profile, id)
	if id == "daily" then
		if profile.dailyClaimed then return "AlreadyClaimed", 0 end
		profile.dailyClaimed = true
		profile.points += Rules.DailyPoints
		return "Claimed", Rules.DailyPoints
	end
	for _, milestone in ipairs(Rules.Milestones) do
		if milestone.id == id then
			if profile.claimed[id] then return "AlreadyClaimed", 0 end
			if profile.seconds < milestone.seconds then return "Locked", 0 end
			profile.claimed[id] = true
			profile.points += milestone.points
			return "Claimed", milestone.points
		end
	end
	return "Invalid", 0
end

return Rules
