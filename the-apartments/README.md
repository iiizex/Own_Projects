# THE APARTMENTS

**Created by Naoufal El Koraychy ([vv01id](https://github.com/vv01id)).**

THE APARTMENTS is a Roblox hangout and roleplay game where players can meet new people, socialize in apartments, and chat in different languages. It builds on my earlier Roblox projects and is part of the work I do with Roblox Studio, Luau, and Blender.

![Apartment Passport and rewards in a Roblox Studio playtest](passport.jpg)

## Apartment Passport

- **Country flags.** Players can opt in to display their Roblox country flag next to their name. A nearby player can tap or click it to discover the country.
- **Country index.** The Passport tracks 57 discoverable countries. Each country unlocks once per player, and a new discovery triggers a notification.
- **Daily and playtime rewards.** Players earn Passport Points from a daily claim and from reaching 5, 15, and 30 minutes in the experience. The reward cycle resets at midnight UTC.
- **Progress between sessions.** The server validates discovery distance, visibility, reward eligibility, and duplicate claims. A dedicated DataStore holds Passport progress in the live experience.

## Roblox Studio tests

A two-player Studio test verified that discovery is refused at a distance, that a nearby flag unlocks France in the index, and that duplicate discovery is refused. A desktop playtest verified the flag above the avatar, the daily reward and its duplicate guard, and the playtime reward lock. Studio tests use a separate in-memory profile so they leave live player data alone.

## Source

| File | Purpose |
|---|---|
| [Country catalog and flag renderer](src/ApartmentPassportCountries.luau) | Country names and artwork drawn with Roblox UI objects. |
| [Passport rules](src/ApartmentPassportRules.luau) | Daily reset, unique discoveries, time tracking, and reward eligibility. |
| [Server script](src/ApartmentPassportService.server.luau) | Country sharing, server validation, and persistent profiles. |
| [Client script](src/ApartmentPassportClient.client.luau) | Passport panel, reward controls, clickable flags, and notifications. |

The source folder contains the Passport feature. The apartment map and the existing game systems are kept in the Roblox Studio project.
