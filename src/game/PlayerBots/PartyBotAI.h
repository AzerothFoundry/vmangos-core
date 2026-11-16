/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#ifndef MANGOS_PARTYBOTAI_H
#define MANGOS_PARTYBOTAI_H

#include "CombatBotBaseAI.h"
#include "PartyBotServices.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include <map>
#include <utility>

class Spell;

class PartyBotAI : public CombatBotBaseAI
{
public:
    PartyBotAI() : CombatBotBaseAI() { m_updateTimer.Reset(1000); }

    PartyBotAI(Player* pLeader, Player* pClone, CombatBotRoles role, uint8 race, uint8 class_, uint8 level, uint32 mapId, uint32 instanceId, float x, float y, float z, float o)
        : CombatBotBaseAI(), m_race(race), m_class(class_), m_level(level), m_mapId(mapId), m_instanceId(instanceId), m_x(x), m_y(y), m_z(z), m_o(o)
    {
        m_role = role;
        m_leaderGuid = pLeader->GetObjectGuid();
        m_cloneGuid = pClone ? pClone->GetObjectGuid() : ObjectGuid();
        m_updateTimer.Reset(2000);
    }
    PartyBotAI(Player* pLeader, uint32 mapId, uint32 instanceId, float x, float y, float z, float o)
        : CombatBotBaseAI(), m_mapId(mapId), m_instanceId(instanceId), m_x(x), m_y(y), m_z(z), m_o(o)
    {
        m_role = ROLE_INVALID;
        m_leaderGuid = pLeader->GetObjectGuid();
        m_updateTimer.Reset(2000);
    }

    bool OnSessionLoaded(PlayerBotEntry* entry, WorldSession* sess) override;
    void OnPlayerLogin() override;
    void UpdateAI(uint32 const diff) override;
    void OnPacketReceived(WorldPacket const* packet) override;

    void CloneFromPlayer(Player const* pPlayer);
    void AddToPlayerGroup();

    bool CanTryToCastSpell(Unit const* pTarget, SpellEntry const* pSpellEntry) const final;
    virtual Player* GetPartyLeader() const;
    bool AttackStart(Unit* pVictim);
    Unit* SelectAttackTarget(Player* pLeader) const;
    Unit* SelectPartyAttackTarget() const;
    Player* SelectResurrectionTarget() const;
    Player* SelectShieldTarget() const;
    Unit* GetMarkedTarget(RaidTargetIcon mark) const;
    bool CanUseCrowdControl(SpellEntry const* pSpellEntry, Unit* pTarget) const;
    SpellCastResult CastPartySpell(Unit* target, SpellEntry const* spell, bool triggered);
    SpellCastResult CastPartySpell(Unit* target, uint32 spellId, bool triggered);
    bool DrinkAndEat();
    bool TryResurrectParty();
    bool OwnsResurrectionApproach() const;
    void StopResurrectionApproach();
    void PrepareRecoveryCast(bool stopMoving);
    bool TryEmergencyHeal();
    bool TryRecoveryDispel(Unit* target, SpellEntry const* spell);
    bool BuffRaidBlessings();
    void ConfigureRaidSupport();
    bool PartyEngaged() const;
    Unit* ResolveLiveSpellTarget(Spell const* spell) const;
    bool CancelMissingSpellTarget(CurrentSpellTypes slot);
    bool TryRegroupWithTank();
    void UpdatePartyTotems(bool engaged);
    bool SummonPartyTotems();
    char const* m_decisionReason="not_updated";
    uint32 m_decisionAt=0;
    bool m_wasDead=false,m_totemsLeaving=false;
    uint32 m_regroupAt=0,m_tankDiagnosticAt=0,m_orphanTotemAt=0;

    bool ShouldAutoRevive() const;
    bool IsValidDistancingTarget(Unit* pTarget, Unit* pEnemy);
    Unit* GetDistancingTarget(Unit* pEnemy);
    bool RunAwayFromTarget(Unit* pEnemy);
    bool CrowdControlMarkedTargets();
    bool EnterCombatDruidForm();
    bool ShouldEnterStealth() const;
    bool EnterStealthIfNeeded(SpellEntry const* pStealthSpell);

    bool CheckForDispelTargets();
    void UpdateInCombatAI() final;
    void UpdateOutOfCombatAI() final;
    void UpdateInCombatAI_Paladin() final;
    void UpdateOutOfCombatAI_Paladin() final;
    void UpdateInCombatAI_Shaman() final;
    void UpdateOutOfCombatAI_Shaman() final;
    void UpdateInCombatAI_Hunter() final;
    void UpdateOutOfCombatAI_Hunter() final;
    void UpdateInCombatAI_Mage() final;
    void UpdateOutOfCombatAI_Mage() final;
    void UpdateInCombatAI_Priest() final;
    void UpdateOutOfCombatAI_Priest() final;
    void UpdateInCombatAI_Warlock() final;
    void UpdateOutOfCombatAI_Warlock() final;
    bool PrioritizeTankSunder(Unit* target);
    void UpdateInCombatAI_Warrior() final;
    void UpdateOutOfCombatAI_Warrior() final;
    void UpdateInCombatAI_Rogue() final;
    void UpdateOutOfCombatAI_Rogue() final;
    void UpdateInCombatAI_Druid() final;
    void UpdateOutOfCombatAI_Druid() final;

    std::vector<RaidTargetIcon> m_marksToCC;
    std::vector<RaidTargetIcon> m_marksToFocus;
    ShortTimeTracker m_updateTimer;
    ObjectGuid m_leaderGuid;
    ObjectGuid m_cloneGuid;
    uint8 m_race = 0;
    uint8 m_class = 0;
    uint8 m_level = 0;
    uint32 m_mapId = 0;
    uint32 m_instanceId = 0;
    float m_x = 0.0f;
    float m_y = 0.0f;
    float m_z = 0.0f;
    float m_o = 0.0f;
    uint32 m_presetSpecId = 0;
    uint32 m_presetGearId = 0;
    uint32 m_ownerReferenceSpec = 0;
    float m_ownerGearRatio = 0;
    float m_appliedGearRatio = 0;
    float m_presetTargetRatio = 0;
    uint32 m_presetEquipped = 0;
    uint32 m_presetKnownSpells = 0;
    uint32 m_presetTotalSpells = 0;
    bool m_presetPhase6 = false;
    uint32 m_presetExpectedItems = 0;
    std::map<uint8, std::pair<uint32,uint32>> m_presetChosenItems;
    bool m_presetLimited = false;
    std::string m_presetReport;
    PartyBotServiceState m_service;
    bool m_quickRaid = false;
    bool m_resetSpellData = false;
    ObjectGuid m_resurrectionApproachTarget;
    uint32 m_resurrectionApproachStarted = 0;
    std::map<uint64, uint32> m_failedResurrectionTargets;
};

#endif
