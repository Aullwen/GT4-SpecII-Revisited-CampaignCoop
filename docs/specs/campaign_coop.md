# The co-op campaign

The players of an online lobby race an event of Gran Turismo mode as one team (blue) against the event's own cars, driven by
the computer (red). It is an option of the online lobby, off until the host turns it on; a lobby without it sends exactly what it sent before.
The host chooses the event; each player keeps their own saved game: garage, credits, settings and progress are never sent
or shared, and each copy puts the race's gains into its own save.

## Points

| For | Points |
|---|---|
| each car of the **other team** classified behind | 100 |
| finishing first | 50 |

A teammate behind gives nothing. The team with the most points wins; no two teams can have as many (the 50 points settle it).
Cars are not rated or balanced. Examples (`tests/test_net_campaign.cpp`):

| Race | Places | Players | CPU |
|---|---|---|---|
| 2 against 6 | players 3rd, 5th | 700 | 550 |
| 3 against 6 | players 2nd, 5th, 8th | 900 | 950 |

- A player who did not finish (left, lost the connection, or had not arrived when the host went back to the lobby) is not
  classified: no points, and counted behind every classified car.
- A CPU car still racing when the players are done is classified by its place on the road, behind those that finished.
- Nobody classified: no team wins.

## Gains

From the event's prizes **on each player's own disc**, once a race:

| Result | Credits | The event's record |
|---|---|---|
| The team wins, the player finished | the event's 1st prize | won (its prize car comes as the game gives it) |
| The team loses, the player finished | half the prize of the player's own place (6th's from the 6th on) | the player's place, 2nd at best |
| The player is not classified | none | none |

The car's distance and condition go into the garage in every case, as after a race alone. The game then saves as it does by itself
(the Autosave option).

## Events

The lobby lists the event halls' single events whose course the lobby has. Left out: championships (a series with points
of its own), races against the clock, races of more than 99 laps, and events without a field of their own. The course and
the laps are the event's; the host chooses how many CPU cars (6 at first), drawn from the event's own field with its
parts and settings, anew for each race. They drive with the event's own pace unless the host sets the lobby's boost.

A car must be of the player's garage and pass the event's own rules: the check is the game's script
(`getViolatedRegulation`), run on each copy for every player's car. The license is checked by each copy in its own saved
game. The lobby's own car rules still apply. The race is otherwise the lobby's: a standing start, its tire wear and ghosts.

## What travels

The host's record (`docs/specs/net.md`) ends with an extension, only when an event is set or a race has had a result:

`u8 'E'`, u8 the size of what follows, str the event's RACE label, u16 the round of the last result (0: none), u8 its number of
cars, then for each in finishing order u8 its id and u8 flags (1: classified).

The host's order is the result for everyone; no credits travel. If the host is gone before it is sent, a copy uses its own
view of the race when every car was done while the connection held; otherwise the race counts for nothing.
A version of the game without the campaign skips the extension: it would race such a lobby as an ordinary one, but
refuses most of the event's cars (their settings go outside a player's), so everyone needs a version that has it.

## What runs where

| Part | Where |
|---|---|
| Classification, points, gains | `net/campaign.*` |
| The record, the checks between players | `net/lobby.*` |
| The event's cars as they travel | `net/car_choice.*` (`CarBuilder::opponent`) |
| Events, rules, licenses, the gains into the save | `menu/campaign.*` |
| The lobby's rows and page, when a gain is paid | `app/screen_online_lobby.cpp` |
| The score during and after the race | `app/race_online_ui.*`, `app/screen_race.cpp` |

`net_campaign_*` tests cover the points, the gains and the record between two lobbies. What needs a disc (the events' list,
the rules' check, the field, the payment into a save) has no automatic test yet.
