#!/usr/bin/env python3
"""Checks the Void Breaker design data and simulates the economy.

Run: python3 tools/check_design.py
Exits with 1 if a rule fails. The simulation is a planning model, not a playtest:
it assumes a share of shots hit (ACCURACY) and an average performance bonus.
"""
import json
import sys
from pathlib import Path

DATA = Path(__file__).resolve().parent.parent / "Content" / "Data"
ACCURACY = 0.6
PERFORMANCE = 0.5  # share of the maximum performance bonus an average player earns
MAX_LINE = 110
MAX_LINES_PER_SCENE = 6
BOSS_SECONDS = (45, 180)

errors = []


def check(ok, message):
    if not ok:
        errors.append(message)


def load(name):
    rows = json.loads((DATA / f"{name}.json").read_text(encoding="utf-8"))
    if isinstance(rows, list):
        names = [r["Name"] for r in rows]
        check(len(names) == len(set(names)), f"{name}: duplicate Name")
        return {r["Name"]: r for r in rows}
    return rows


ships, weapons, upgrades, pickups, enemies, bosses, missions, dialogue, economy = map(
    load, "ships weapons upgrades pickups enemies bosses missions dialogue economy".split())
campaign = sorted(missions.values(), key=lambda m: m["Number"])
fleet = sorted(ships.values(), key=lambda s: s["Tier"])


def check_content():
    check([m["Number"] for m in campaign] == [1, 2, 3, 4, 5, 6], "campaign must be missions 1-6")
    check([s["Tier"] for s in fleet] == [1, 2, 3, 4, 5], "fleet must be tiers 1-5")
    check(fleet[0]["Price"] == 0, "the first ship must be free")
    for a, b in zip(fleet, fleet[1:]):
        check(b["Price"] > a["Price"], f"{b['Name']} must cost more than {a['Name']}")
        check(b["Damage"] * b["FireRate"] > a["Damage"] * a["FireRate"], f"{b['Name']} must out-damage {a['Name']}")
    for m in campaign:
        n = m["Number"]
        for key, kind in (("Boss", "Boss"), ("MiniBoss", "MiniBoss")):
            name = m[key]
            if name is None:
                check(key == "MiniBoss", f"mission {n} has no boss")
                continue
            check(name in bosses, f"mission {n}: unknown {key} {name}")
            if name in bosses:
                check(bosses[name]["Mission"] == n and bosses[name]["Kind"] == kind, f"{name}: wrong mission or kind")
        for wave in m["Waves"]:
            for unit in wave["Units"]:
                check(unit["Enemy"] in enemies, f"mission {n}: unknown enemy {unit['Enemy']}")
                if unit["Enemy"] in enemies:
                    check(enemies[unit["Enemy"]]["FirstMission"] <= n, f"mission {n}: {unit['Enemy']} appears too early")


def check_difficulty():
    for a, b in zip(campaign, campaign[1:]):
        check(wave_health(b) > wave_health(a), f"mission {b['Number']} is not tougher than {a['Number']}")
        check(bosses[b["Boss"]]["Health"] > bosses[a["Boss"]]["Health"], f"boss {b['Boss']} is not tougher")


def check_dialogue():
    scenes = {}
    for line in dialogue.values():
        scenes.setdefault((line["Mission"], line["Trigger"]), []).append(line)
        check(len(line["Text"]) <= MAX_LINE, f"{line['Name']}: {len(line['Text'])} characters, limit {MAX_LINE}")
    for m in campaign:
        for trigger in ("Intro", "Combat", "BossIntro", "BossDefeat", "Complete"):
            check((m["Number"], trigger) in scenes, f"mission {m['Number']}: no {trigger} dialogue")
        if m["MiniBoss"]:
            check((m["Number"], "MiniBoss") in scenes, f"mission {m['Number']}: no MiniBoss dialogue")
    for key, lines in scenes.items():
        check(len(lines) <= MAX_LINES_PER_SCENE, f"scene {key}: too long")
    return scenes


def wave_health(m):
    return m["EnemyHealthScale"] * sum(
        enemies[u["Enemy"]]["Health"] * u["Count"] for w in m["Waves"] for u in w["Units"])


def payout(m, first):
    kills = sum(enemies[u["Enemy"]]["Points"] * u["Count"] for w in m["Waves"] for u in w["Units"])
    kills += bosses[m["Boss"]]["Points"] + (bosses[m["MiniBoss"]]["Points"] if m["MiniBoss"] else 0)
    kills *= m["PointsScale"]
    bonus = m["FirstClearBonus"] * (1 if first else economy["ReplayBonusShare"])
    return round(kills * (1 + economy["PerformanceBonusMax"] * PERFORMANCE) + bonus)


class Player:
    def __init__(self, buys):
        self.buys, self.wallet, self.ship, self.levels, self.cleared = buys, 0, fleet[0], {u: 0 for u in upgrades}, 0

    def dps(self):
        rate = 1 + self.levels["FireRate"] * upgrades["FireRate"]["BonusPerLevel"]
        damage = 1 + self.levels["LaserDamage"] * upgrades["LaserDamage"]["BonusPerLevel"]
        return self.ship["Damage"] * damage * self.ship["FireRate"] * rate

    def shop(self):
        if not self.buys:
            return
        for ship in reversed(fleet):
            if ship["Tier"] > self.ship["Tier"] and ship["UnlockMission"] <= self.cleared and ship["Price"] <= self.wallet:
                self.wallet -= ship["Price"]
                self.ship = ship
                break
        budget = self.wallet * 0.4  # saves the rest for the next ship
        while True:
            options = [(u["Costs"][self.levels[n]], n) for n, u in upgrades.items() if self.levels[n] < len(u["Costs"])]
            if not options or min(options)[0] > budget:
                return
            cost, name = min(options)
            budget -= cost
            self.wallet -= cost
            self.levels[name] += 1


def simulate(buys):
    player, report = Player(buys), []
    for m in campaign:
        seconds = bosses[m["Boss"]]["Health"] / (player.dps() * ACCURACY)
        earned = payout(m, True)
        report.append((m["Number"], player.ship["Name"], sum(player.levels.values()), round(player.dps()), round(seconds), earned))
        player.wallet += earned
        player.cleared = m["Number"]
        player.shop()
    return player, report


def report_errors():
    print("\nFAILED\n - " + "\n - ".join(errors))
    return 1


def main():
    check_content()
    scenes = check_dialogue()
    if errors:  # later steps look up the names checked above
        return report_errors()
    check_difficulty()
    print(f"{len(fleet)} ships, {len(enemies)} enemy types, {sum(b['Kind'] == 'Boss' for b in bosses.values())} bosses, "
          f"{sum(b['Kind'] == 'MiniBoss' for b in bosses.values())} mini-bosses, {len(dialogue)} dialogue lines in {len(scenes)} scenes")
    for label, buys in (("Average player, no replays", True), ("Never buys anything", False)):
        player, report = simulate(buys)
        print(f"\n{label}\n mission  ship        upgrades  dps  boss seconds  points earned")
        for n, ship, levels, dps, seconds, earned in report:
            print(f"    {n}     {ship:<11} {levels:>5} {dps:>7} {seconds:>10} {earned:>14,}")
            if buys:
                check(BOSS_SECONDS[0] <= seconds <= BOSS_SECONDS[1], f"mission {n}: boss takes {seconds}s")
        if buys:
            left = max(0, fleet[-1]["Price"] - player.wallet) if player.ship is not fleet[-1] else 0
            total = (sum(s["Price"] for s in fleet) + sum(w["Price"] for w in weapons.values())
                     + sum(sum(u["Costs"]) for u in upgrades.values()))
            replay = payout(campaign[-1], False)
            print(f" after the campaign: {player.ship['Name']}, {player.wallet:,} points left, "
                  f"{-(-left // replay)} mission 6 replays to afford {fleet[-1]['Name']}")
            print(f" everything in the hangar costs {total:,}; first clears pay {sum(r[5] for r in report):,}; a mission 6 replay pays {replay:,}")
    if errors:
        return report_errors()
    print("\nAll checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
