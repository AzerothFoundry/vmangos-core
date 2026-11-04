# Native 1.12 PvP build catalog — candidate data

Status: 18 configured candidates, static audit passed. Not applied to DB, no characters created, no native Player::LearnTalent or equipment/runtime certification. This is not a claim of unique optimal PvP play. Only existing InnoDB premade data rows are proposed; no schema change.

The current live53 premades are PvE. These new IDs62001–62018 contain actual different talent allocations and core PvP abilities. The first per-class allocations reuse the previously reviewed explicit PvP draft, but **not its blocked SQL**. The other nine are new purpose-oriented candidate allocations built through native tier/prerequisite eligibility, then validated independently from final rank totals and through a51-step legal LearnTalent order.

|Class|First|Second|Required weapon/role audit|
|---|---|---|---|
|Warrior|31/20 Arms/Enrage, Mortal Strike/Piercing Howl|31/5/15 Arms/Last Stand|2H sword; optional shield must really exist before shield actions. Do not reuse Fury DW as verified2H.|
|Paladin|20/0/31 Retribution control|31/20/0 Holy support|Ret2H vs healer weapon/shield; Alliance only.|
|Hunter|0/31/20 MM/Survival|31/20/0 BM/Aimed|ranged weapon/ammo, actual trained pet. BM lacks Scatter Shot and must not cast it.|
|Rogue|21/3/27 CB/Hemorrhage/Prep|21/8/22 CB/Prep dagger|Second requires daggers; first sword. No silent sword-to-dagger label.|
|Priest|13/0/38 Shadow|31/20/0 Discipline/Holy|Healing vs spell-damage weapon; legal racial learning separate.|
|Shaman|31/0/20 Elemental|0/5/46 Restoration|Caster vs healing; Horde only.|
|Mage|17/0/34 Frost/Counterspell|21/30/0 PoM/Pyro|Second has no Ice Barrier; do not retain incompatible talent skills.|
|Warlock|7/31/13 Soul Link|30/0/21 Shadow Mastery/Ruin|Caster stamina gear; actual pet skills belong to pet, not owner.|
|Druid|1/29/21 Feral/Nature's Swiftness|0/11/40 Restoration/Feral Charge|Feral vs healing, role-specific weapon and runtime form logic.|

`pvp-build-catalog.json` is authoritative for exact point totals, talent IDs, selected final ranks,51 native zero-based LearnTalent calls, required core skills and current gear restrictions. Ratios in this table use conventional tree order; JSON uses exact TalentTab IDs.

## Spell compilation and ownership

Class baselines came from existing native level60 class premade rows. All spells related to **any** talent through the current5875 `spell_chain` were removed first. The selected final passive talent rank is retained exactly; never expand a1/5 talent to5/5. An active single-rank talent can add its highest trainer rank at or below60 in its current native chain. ObjectMgr::ApplyPremadeSpecTemplateToPlayer prelearns a talent root before its trained rank; current NativeLearnTalent/rank data still needs actual disposable-bot validation.

Every proposed owner spell passed a separate ownership audit: selected TalentTab class, explicit SkillLineAbility classMask, or class-specific SkillRaceClassInfo line. General level60 Riding33391/skill762 is the only explicitly allowed shared exception. Race-restricted/notRace spells are excluded from common templates; Mage faction teleports were excluded. Priest Fear Ward/Devouring Plague/Desperate Prayer must come from actual native class/race default/trainer/quest learning, never a common priest template. No fabricated racial assignment is supplied here.

The common Hunter/Warlock pet abilities3110/6307/17767/7814/17253/2649/7371/16827 are absent. Ownership auditing is based on native masks/skill associations, not name matching. Pet learning remains the native pet system. The audit does not bypass trainer quest/reputation/race restrictions, so any later augmentation must run native class/race legality.

`requiredGear.current610xxCompatible` is null, deliberately UNKNOWN. Role equality is necessary but does not prove weapon, specialization, faction/rank, item stats, enchant or pet/ammo correctness. Do not disable runtime role verification to force these templates onto existing610xx kits. Audit and generate matching item templates before migration. The current JSON uses role1 melee,2 ranged,4 healer.

## Read-only validation and guarded SQL

Supply your own original DBCs outside the checkout:

```
python3 tools/world-pvp-expansion/audit_catalog.py --catalog data/world-pvp-expansion/pvp-build-catalog.json --talent-dbc /private/Talent.dbc --talent-tab-dbc /private/TalentTab.dbc
python3 tools/world-pvp-expansion/owner_audit.py --catalog data/world-pvp-expansion/pvp-build-catalog.json --talent-dbc /private/Talent.dbc --talent-tab-dbc /private/TalentTab.dbc --skill-ability-dbc /private/SkillLineAbility.dbc --skill-race-class-dbc /private/SkillRaceClassInfo.dbc --chain-json /private/native-spell-chain.json
```

The chain input is a read-only dump of `[spell_id,prev_spell,first_spell,rank,req_spell]` for build_min<=5875<=build_max, ordered by spell_id/build_min with the latest row selected per ID. Do not commit DBCs, credentials or a complete install. Static results and DBC SHA are in static-audit.json/spell-owner-audit.json.

SQL is an operator-reviewed candidate, not automatically executed by either tool. It checks that both premade tables have **zero** rows in62001–62018 before inserting18 templates/1123 spell rows in one transaction. Existing IDs block the entire insert set (applied_if_one=0); never overwrite/rename existing rows or treat that as idempotent success. Verify actual complete sets on readback. Both tables are existing InnoDB; this says nothing about atomicity of later mixed-engine character saves. Native caches require the existing reload/restart workflow after explicit operator application.

## Research boundary

Native1.12 Talent/TalentTab/SkillLineAbility/SkillRaceClassInfo and current5875 spell-chain data are the legality authority. Strategy references help justify roles/core abilities, but exact alternative point allocations are this project's auditable initial proposals, **not copied purported optimal builds**. No TBC/WotLK/SoD or modified Forever talent is included.

Original Classic guide references: https://www.icy-veins.com/wow-classic/classic-warrior-pvp-guide ; https://www.icy-veins.com/wow-classic/classic-paladin-pvp-guide ; https://www.icy-veins.com/wow-classic/classic-priest-pvp-guide ; https://www.icy-veins.com/wow-classic/classic-mage-pvp-guide ; https://www.warcrafttavern.com/wow-classic/guides/warlock-pvp . Their broad roles do not establish our exact51point optimality. Formal evaluation must compare per-class matchups and actual native learned-spell/gear readback.
