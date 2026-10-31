// SPDX-License-Identifier: GPL-2.0-or-later
#include "PlayerBotMatch.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include "Bag.h"
#include "BattleBotAI.h"
#include "BattleGround.h"
#include "BattleGroundMgr.h"
#include "Item.h"
#include "ItemPrototype.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerBotMgr.h"
#include "Utilities/Random.h"
#include "World.h"

namespace BotMatch
{
    namespace
    {
        struct Spawn
        {
            uint32 guid;
            Team team;
            uint8 playerClass;
            CombatBotRoles role;
        };
        struct Request
        {
            std::shared_ptr<Profile> profile;
            std::vector<Spawn> bots;
            uint32 clientInstance = 0;
            std::string report;
            bool cancelRequested = false;
            uint32 configured = 0, limited = 0, waitingMs = 0;
        };
        std::map<ObjectGuid, Request> requests;
        std::recursive_mutex requestMutex;
        uint64 nextRequest = 0;
        uint32 timer = 0;
        std::map<ObjectGuid, std::string> lastResults;
        bool ScoredSlot(uint8 slot) { return slot != EQUIPMENT_SLOT_BODY && slot != EQUIPMENT_SLOT_TABARD; }
        bool Military(ItemPrototype const* item)
        {
            if (!item || item->Class != ITEM_CLASS_ARMOR || !item->ItemSet || !item->RequiredHonorRank)
                return false;
            switch (item->InventoryType)
            {
            case INVTYPE_HEAD:
            case INVTYPE_SHOULDERS:
            case INVTYPE_CHEST:
            case INVTYPE_ROBE:
            case INVTYPE_HANDS:
            case INVTYPE_LEGS:
            case INVTYPE_FEET:
                return true;
            default:
                return false;
            }
        }
        uint32 Primary(uint8 cls, CombatBotRoles role)
        {
            if (cls == CLASS_WARRIOR || (cls == CLASS_PALADIN && role != ROLE_HEALER))
                return ITEM_MOD_STRENGTH;
            if (cls == CLASS_HUNTER || cls == CLASS_ROGUE || ((cls == CLASS_DRUID || cls == CLASS_SHAMAN) && role == ROLE_MELEE_DPS))
                return ITEM_MOD_AGILITY;
            return ITEM_MOD_INTELLECT;
        }
        bool Eligible(Player* player, ItemPrototype const* item, bool ignoreHonor = false)
        {
            if (!item || item->HasExtraFlag(ITEM_EXTRA_NOT_OBTAINABLE) || (item->Class != ITEM_CLASS_ARMOR && item->Class != ITEM_CLASS_WEAPON))
                return false;
            if (item->InventoryType == INVTYPE_TABARD || item->InventoryType == INVTYPE_BODY)
                return false;
            if (item->SourceQuestRaces && !(item->SourceQuestRaces & player->GetRaceMask()))
                return false;
            if (item->SourceQuestClasses && !(item->SourceQuestClasses & player->GetClassMask()))
                return false;
            if (item->SourceQuestLevel > int32(player->GetLevel()))
                return false;
            if (item->SourceQuestLevel < 0 && !item->RequiredLevel && item->ItemLevel > player->GetLevel())
                return false;
            if (item->RequiredReputationFaction && uint32(player->GetReputationRank(item->RequiredReputationFaction)) < item->RequiredReputationRank)
                return false;
            return player->CanUseItem(item, !ignoreHonor) == EQUIP_ERR_OK;
        }
        uint32 OrdinaryFreeSlots(Player const* player)
        {
            uint32 count = 0;
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
                if (!player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    ++count;
            for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
                if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    if (item->GetProto()->Class == ITEM_CLASS_CONTAINER && item->GetProto()->SubClass == ITEM_SUBCLASS_CONTAINER)
                        count += static_cast<Bag*>(item)->GetFreeSlots();
            return count;
        }
        void HonorForItem(Player* player, ItemPrototype const* item)
        {
            if (player->GetHonorMgr().GetHighestRank().rank < item->RequiredHonorRank)
                player->GetHonorMgr().SetHighestRank(uint8(item->RequiredHonorRank));
            if (player->GetHonorMgr().GetRank().rank < item->RequiredHonorRank)
            {
                HonorRankInfo rank;
                rank.rank = uint8(item->RequiredHonorRank);
                player->GetHonorMgr().CalculateRankInfo(rank);
                player->GetHonorMgr().SetRank(rank);
            }
            player->SetByteValue(PLAYER_FIELD_BYTES, PLAYER_FIELD_BYTES_OFFSET_HIGHEST_HONOR_RANK, player->GetHonorMgr().GetHighestRank().rank);
            player->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_HONOR_RANK, player->GetHonorMgr().GetRank().rank);
        }
        void Remove(Request& request)
        {
            for (auto const& bot : request.bots)
                sPlayerBotMgr.RequestBotRemoval(bot.guid);
            request.bots.clear();
        }
        Request* Find(uint64 id)
        {
            for (auto& pair : requests)
                if (pair.second.profile->requestId == id)
                    return &pair.second;
            return nullptr;
        }
    } // namespace
    float GearScore(Player const* player)
    {
        if (!player)
            return 0;
        float total = 0, weights = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            if (!ScoredSlot(slot))
                continue;
            float weight = (slot == EQUIPMENT_SLOT_MAINHAND || (slot == EQUIPMENT_SLOT_RANGED && player->GetClass() == CLASS_HUNTER)) ? 2.0f : 1.0f;
            Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item && slot == EQUIPMENT_SLOT_OFFHAND)
            {
                Item* main = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
                if (main && main->GetProto()->InventoryType == INVTYPE_2HWEAPON)
                    item = main;
            }
            weights += weight;
            if (item)
                total += item->GetProto()->ItemLevel * weight;
        }
        return weights ? total / weights : 0;
    }
    uint32 CountPvpSetPieces(Player const* player)
    {
        uint32 count = 0;
        if (player)
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    if (Military(item->GetProto()))
                        ++count;
        return count;
    }
    bool OwnsQueue(BattleGroundQueueTypeId queue, BattleGroundBracketId bracket)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        for (auto const& pair : requests)
            if (pair.second.profile->queue == queue && pair.second.profile->bracket == bracket)
                return true;
        return false;
    }
    bool Active(uint64 id)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        return Find(id) != nullptr;
    }
    uint32 DesiredInstance(uint64 id)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        Request* request = Find(id);
        return request ? request->clientInstance : 0;
    }
    bool CanAcceptInvite(uint64 id, Player* bot)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        Request* r = Find(id);
        if (!r || !bot)
            return false;
        Player* owner = sObjectAccessor.FindPlayer(r->profile->owner);
        if (!owner)
            return false;
        auto type = BattleGroundMgr::BgTemplateId(r->profile->queue);
        if (owner->GetLevel() != r->profile->level || owner->GetBattleGroundBracketIdFromLevel(type) != r->profile->bracket)
        {
            r->report = "Owner level or bracket changed before invitation acceptance.";
            r->cancelRequested = true;
            return false;
        }
        auto const& queued = sBattleGroundMgr.m_battleGroundQueues[r->profile->queue].m_queuedPlayers;
        auto entry = queued.find(bot->GetObjectGuid());
        if (entry == queued.end())
            return false;
        uint32 expected = owner->InBattleGround() ? owner->GetBattleGroundId() : 0;
        auto human = queued.find(owner->GetObjectGuid());
        if (!expected && human != queued.end())
            expected = human->second.groupInfo->isInvitedToBgInstanceGuid;
        if (!expected)
            return false;
        if (expected != entry->second.groupInfo->isInvitedToBgInstanceGuid)
        {
            r->report = "Bot and owner received different instances; refusing bot entry.";
            r->cancelRequested = true;
            return false;
        }
        return true;
    }
    void Report(uint64 id, std::string const& result)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        if (Request* request = Find(id))
        {
            ++request->configured;
            if (result.find("limited:") != std::string::npos)
            {
                ++request->limited;
                request->report = result;
            }
            else if (request->report.empty())
                request->report = result;
        }
    }

    bool Begin(Player* owner, BattleGroundQueueTypeId queue, Options const& options, std::string& result)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        if (!owner || owner->IsBot())
        {
            result = "A real player is required.";
            return false;
        }
        if (queue != BATTLEGROUND_QUEUE_WS && queue != BATTLEGROUND_QUEUE_AB && queue != BATTLEGROUND_QUEUE_AV)
        {
            result = "Unsupported battleground.";
            return false;
        }
        if (!(options.minFactor > 0 && options.minFactor <= options.maxFactor && options.maxFactor <= 3) || options.minPvpPieces < -1 || options.maxPvpPieces < -1 || options.minPvpPieces > 6 || options.maxPvpPieces > 6 || options.healersPerTeam > 40)
        {
            result = "Invalid match limits.";
            return false;
        }
        BattleGroundTypeId type = BattleGroundMgr::BgTemplateId(queue);
        BattleGroundBracketId bracket = owner->GetBattleGroundBracketIdFromLevel(type);
        if (bracket == BG_BRACKET_ID_NONE || (!owner->InBattleGroundQueueForBattleGroundQueueType(queue) && !(owner->InBattleGround() && owner->GetBattleGround()->GetTypeID() == type)))
        {
            result = "Join the matching battleground queue first; your level is never changed automatically.";
            return false;
        }
        if (requests.count(owner->GetObjectGuid()) || OwnsQueue(queue, bracket))
        {
            result = "A test owner already controls this queue/bracket. Cancel that request first.";
            return false;
        }
        auto const& queued = sBattleGroundMgr.m_battleGroundQueues[queue].m_queuedPlayers;
        for (auto const& pair : queued)
        {
            Player* other = sObjectAccessor.FindPlayer(pair.first);
            if (pair.first != owner->GetObjectGuid() && (!other || other->GetBattleGroundBracketIdFromLevel(type) == bracket))
            {
                result = "Other players/bots already occupy this test bracket; refusing to mix requests.";
                return false;
            }
        }
        BattleGround* bg = sBattleGroundMgr.GetBattleGroundTemplate(type);
        if (!bg)
        {
            result = "Battleground template is unavailable.";
            return false;
        }
        if (owner->InBattleGround())
        {
            for (auto const& member : owner->GetBattleGround()->GetPlayers())
                if (member.first != owner->GetObjectGuid())
                {
                    result = "Existing instance contains other players/bots; refusing to mix test requests.";
                    return false;
                }
        }
        Request request;
        if (owner->InBattleGround())
            request.clientInstance = owner->GetBattleGround()->GetClientInstanceID();
        else
        {
            auto own = queued.find(owner->GetObjectGuid());
            if (own != queued.end() && own->second.groupInfo->isInvitedToBgInstanceGuid)
                if (BattleGround* invited = sBattleGroundMgr.GetBattleGround(own->second.groupInfo->isInvitedToBgInstanceGuid, type))
                    request.clientInstance = invited->GetClientInstanceID();
        }
        request.profile = std::make_shared<Profile>();
        Profile& profile = *request.profile;
        profile.owner = owner->GetObjectGuid();
        profile.requestId = ++nextRequest;
        profile.queue = queue;
        profile.bracket = bracket;
        profile.level = owner->GetLevel();
        profile.score = GearScore(owner);
        profile.pvpPieces = CountPvpSetPieces(owner);
        profile.honorRank = owner->GetHonorMgr().GetHighestRank().rank;
        profile.options = options;
        if (profile.options.minPvpPieces < 0)
            profile.options.minPvpPieces = profile.pvpPieces ? int(profile.pvpPieces) - 1 : 0;
        if (profile.options.maxPvpPieces < 0)
            profile.options.maxPvpPieces = std::min<int>(6, profile.pvpPieces + 2);
        if (profile.options.minPvpPieces > profile.options.maxPvpPieces)
        {
            result = "Minimum PvP pieces exceeds maximum.";
            return false;
        }
        uint32 const target = bg->GetMinPlayersPerTeam();
        uint32 const healers = options.healersPerTeam ? std::min(options.healersPerTeam, target) : std::max<uint32>(1, (target + 4) / 5);
        // New bots get a per-request immutable snapshot; no global mode is changed.
        requests.emplace(profile.owner, request);
        Request& stored = requests.at(profile.owner);
        for (Team team : {ALLIANCE, HORDE})
        {
            uint32 count = owner->GetTeam() == team ? 1 : 0;
            std::map<uint8, uint32> classes;
            classes[owner->GetClass()] = owner->GetTeam() == team ? 1 : 0;
            for (; count < target; ++count)
            {
                uint32 healerCount = 0, meleeCount = 0, rangedCount = 0;
                if (owner->GetTeam() == team)
                {
                    uint8 ownerClass = owner->GetClass();
                    if ((ownerClass == CLASS_PRIEST && !owner->HasSpell(15473)) || (ownerClass == CLASS_DRUID && !owner->HasSpell(24858) && !owner->HasSpell(17007)) || (ownerClass == CLASS_PALADIN && !owner->HasSpell(20218) && !owner->HasSpell(20925)) || (ownerClass == CLASS_SHAMAN && !owner->HasSpell(17364) && !owner->HasSpell(16166)))
                        ++healerCount;
                    else if (ownerClass == CLASS_WARRIOR || ownerClass == CLASS_ROGUE || ownerClass == CLASS_PALADIN)
                        ++meleeCount;
                    else
                        ++rangedCount;
                }
                for (auto const& bot : stored.bots)
                    if (bot.team == team)
                    {
                        if (bot.role == ROLE_HEALER)
                            ++healerCount;
                        else if (bot.role == ROLE_MELEE_DPS)
                            ++meleeCount;
                        else
                            ++rangedCount;
                    }
                CombatBotRoles role = healerCount < healers ? ROLE_HEALER : (meleeCount <= rangedCount ? ROLE_MELEE_DPS : ROLE_RANGE_DPS);
                std::vector<uint8> choices = role == ROLE_HEALER ? std::vector<uint8>{CLASS_PRIEST, CLASS_DRUID, uint8(team == ALLIANCE ? CLASS_PALADIN : CLASS_SHAMAN)} : role == ROLE_MELEE_DPS ? std::vector<uint8>{CLASS_WARRIOR, CLASS_ROGUE, CLASS_DRUID, uint8(team == ALLIANCE ? CLASS_PALADIN : CLASS_SHAMAN)} : std::vector<uint8>{CLASS_HUNTER, CLASS_MAGE, CLASS_WARLOCK, CLASS_PRIEST, CLASS_DRUID};
                uint32 least = UINT32_MAX;
                for (uint8 cls : choices)
                    least = std::min(least, classes[cls]);
                choices.erase(std::remove_if(choices.begin(), choices.end(), [&](uint8 cls) { return classes[cls] != least; }), choices.end());
                uint8 cls = SelectRandomContainerElement(choices), race = SelectRandomRaceForClass(cls, team);
                uint32 instance = sMapMgr.GetContinentInstanceId(1, 16224.356f, 16284.763f);
                auto ai = new BattleBotAI(race, cls, profile.level, 1, instance, 16224.356f, 16284.763f, 13.175f, 4.56f, queue, true);
                ai->m_role = role;
                ai->m_matchProfile = stored.profile;
                bool spawned = race && sPlayerBotMgr.AddBot(ai);
                if (!spawned)
                {
                    if (!race)
                        delete ai;
                    else if (ai->botEntry)
                        sPlayerBotMgr.RequestBotRemoval(uint32(ai->botEntry->playerGUID));
                    stored.report = "Some bot spawns failed; request cancelled.";
                    Remove(stored);
                    requests.erase(profile.owner);
                    result = "Bot spawn failed; no other queues were changed.";
                    return false;
                }
                stored.bots.push_back({uint32(ai->botEntry->playerGUID), team, cls, role});
                ++classes[cls];
            }
        }
        lastResults.erase(owner->GetObjectGuid());
        result = Status(owner->GetObjectGuid());
        return true;
    }
    bool Cancel(ObjectGuid owner, std::string& result)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        auto it = requests.find(owner);
        if (it == requests.end())
        {
            result = "No active test request.";
            return false;
        }
        Remove(it->second);
        requests.erase(it);
        result = "Test request cancelled; only its bots were removed.";
        lastResults[owner] = result;
        return true;
    }
    std::string Status(ObjectGuid owner)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        auto it = requests.find(owner);
        if (it == requests.end())
            return lastResults.count(owner) ? lastResults.at(owner) : "No active battleground match request.";
        Request const& r = it->second;
        std::ostringstream out;
        out << "request=" << r.profile->requestId << " queue=" << uint32(r.profile->queue) << " bracket=" << uint32(r.profile->bracket) << " level=" << r.profile->level << " snapshotWeightedItemLevel=" << r.profile->score << " pvpPieces=" << r.profile->pvpPieces << " range=" << r.profile->options.minFactor << "-" << r.profile->options.maxFactor << " pvpTarget=" << r.profile->options.minPvpPieces << "-" << r.profile->options.maxPvpPieces << " bots=" << r.bots.size() << " ready=" << r.configured << " limited=" << r.limited << " instance=" << r.clientInstance;
        if (r.limited)
            out << " unmet=legal gear pool constraints";
        else if (!r.report.empty())
            out << " gear=within requested legal pool";
        return out.str();
    }
    void Tick(uint32 diff)
    {
        std::lock_guard<std::recursive_mutex> guard(requestMutex);
        timer += diff;
        if (timer < 1000)
            return;
        timer = 0;
        for (auto it = requests.begin(); it != requests.end();)
        {
            Request& r = it->second;
            Player* owner = sObjectAccessor.FindPlayer(it->first);
            if (owner && !owner->InBattleGround())
                r.waitingMs += 1000;
            bool missingBot = false;
            for (auto const& bot : r.bots)
                if (!sPlayerBotMgr.HasBot(bot.guid))
                    missingBot = true;
            bool cancel = r.waitingMs > 300000 || missingBot || r.cancelRequested || !owner || (!owner->InBattleGroundQueueForBattleGroundQueueType(r.profile->queue) && !owner->InBattleGround());
            auto type = BattleGroundMgr::BgTemplateId(r.profile->queue);
            if (owner && (owner->GetLevel() != r.profile->level || owner->GetBattleGroundBracketIdFromLevel(type) != r.profile->bracket))
            {
                r.report = "Owner level or bracket changed; the equipment snapshot is invalid.";
                cancel = true;
            }
            if (owner && owner->InBattleGround())
            {
                BattleGround* bg = owner->GetBattleGround();
                if (!bg || bg->GetTypeID() != type)
                    cancel = true;
                else
                {
                    r.clientInstance = bg->GetClientInstanceID();
                    for (auto const& member : bg->GetPlayers())
                        if (member.first != it->first)
                        {
                            bool ownBot = false;
                            for (auto const& bot : r.bots)
                                if (bot.guid == member.first.GetCounter())
                                    ownBot = true;
                            if (!ownBot)
                                cancel = true;
                        }
                }
            }
            auto const& queue = sBattleGroundMgr.m_battleGroundQueues[r.profile->queue].m_queuedPlayers;
            for (auto const& pair : queue)
            {
                Player* p = sObjectAccessor.FindPlayer(pair.first);
                if (p && pair.first != it->first && p->GetBattleGroundBracketIdFromLevel(type) == r.profile->bracket)
                {
                    bool ownBot = false;
                    for (auto const& bot : r.bots)
                        if (bot.guid == p->GetGUIDLow())
                            ownBot = true;
                    if (!ownBot)
                        cancel = true;
                }
            }
            if (cancel)
            {
                lastResults[it->first] = "Request stopped: owner left, queue conflict, bot load failed, timeout, or invitation mismatch. " + r.report;
                Remove(r);
                it = requests.erase(it);
            }
            else
                ++it;
        }
    }
    void EquipMatched(Player* bot, CombatBotRoles role, Profile const& profile, std::string& result)
    {
        if (!bot || !bot->IsBot())
        {
            result = "Refused to alter a real player's gear.";
            return;
        }
        uint32 level = bot->GetLevel();
        bot->GetHonorMgr().SetHighestRank(profile.honorRank);
        HonorRankInfo rank;
        rank.rank = profile.honorRank;
        bot->GetHonorMgr().CalculateRankInfo(rank);
        bot->GetHonorMgr().SetRank(rank);
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (ScoredSlot(slot) && bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                bot->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        std::map<uint8, std::vector<ItemPrototype const*>> ordinary, pvp;
        uint32 primary = Primary(bot->GetClass(), role);
        for (auto const& pair : sObjectMgr.GetItemPrototypeMap())
        {
            ItemPrototype const* item = &pair.second;
            if (!Eligible(bot, item, true))
                continue;
            uint8 slots[4];
            item->GetAllowedEquipSlots(slots, bot->GetClass(), bot->CanDualWield());
            for (uint8 slot : slots)
                if (slot < EQUIPMENT_SLOT_END && ScoredSlot(slot))
                {
                    uint32 skill = item->GetProficiencySkill();
                    if (item->Class == ITEM_CLASS_ARMOR && skill && item->InventoryType != INVTYPE_CLOAK && item->InventoryType != INVTYPE_SHIELD && skill != bot->GetHighestKnownArmorProficiency() && role != ROLE_HEALER)
                        continue;
                    if (slot == EQUIPMENT_SLOT_OFFHAND && item->InventoryType == INVTYPE_HOLDABLE && role == ROLE_MELEE_DPS)
                        continue;
                    (Military(item) ? pvp : ordinary)[slot].push_back(item);
                }
        }
        uint32 possible = pvp.size();
        uint32 requested = urand(profile.options.minPvpPieces, profile.options.maxPvpPieces);
        uint32 targetPvp = std::min(requested, possible);
        std::set<uint8> militarySlots;
        std::vector<uint8> available;
        for (auto const& pair : pvp)
            available.push_back(pair.first);
        while (militarySlots.size() < targetPvp)
        {
            size_t i = urand(0, available.size() - 1);
            militarySlots.insert(available[i]);
            available.erase(available.begin() + i);
        }
        float targetScore = profile.score * frand(profile.options.minFactor, profile.options.maxFactor);
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            auto const& pool = militarySlots.count(slot) ? pvp[slot] : ordinary[slot];
            ItemPrototype const* chosen = nullptr;
            float best = 1e30f;
            for (auto const* item : pool)
            {
                uint16 dest;
                InventoryResult equip = bot->CanEquipItem(slot, dest, item, nullptr, false);
                if (equip != EQUIP_ERR_OK && equip != EQUIP_ERR_CANT_EQUIP_RANK)
                    continue;
                float error = std::abs(float(item->ItemLevel) - targetScore);
                bool hasPrimary = false;
                for (auto const& stat : item->ItemStat)
                    if (stat.ItemStatType == primary && stat.ItemStatValue > 0)
                        hasPrimary = true;
                if (!hasPrimary)
                    error += 5;
                if (error < best)
                {
                    best = error;
                    chosen = item;
                }
            }
            if (chosen)
            {
                HonorForItem(bot, chosen);
                uint16 dest;
                if (bot->CanEquipItem(slot, dest, chosen, nullptr, false) == EQUIP_ERR_OK)
                    bot->StoreNewItemInBestSlots(chosen->ItemId, 1);
            }
        }
        // Empty source slots are part of the snapshot score. Do not overgear a fresh
        // character merely because the bot has legal candidates in every armor slot.
        for (uint32 step = 0; step < EQUIPMENT_SLOT_END && GearScore(bot) > profile.score * profile.options.maxFactor; ++step)
        {
            float totalWeight = 18.0f + (bot->GetClass() == CLASS_HUNTER ? 1.0f : 0.0f);
            float current = GearScore(bot), bestError = std::abs(current - targetScore);
            uint8 removeSlot = EQUIPMENT_SLOT_END;
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            {
                if (!ScoredSlot(slot) || slot == EQUIPMENT_SLOT_MAINHAND || (slot == EQUIPMENT_SLOT_RANGED && bot->GetClass() == CLASS_HUNTER))
                    continue;
                Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                if (!item || Military(item->GetProto()))
                    continue;
                float reduced = current - float(item->GetProto()->ItemLevel) / totalWeight;
                if (reduced >= profile.score * profile.options.minFactor && std::abs(reduced - targetScore) < bestError)
                {
                    bestError = std::abs(reduced - targetScore);
                    removeSlot = slot;
                }
            }
            if (removeSlot == EQUIPMENT_SLOT_END)
                break;
            bot->DestroyItem(INVENTORY_SLOT_BAG_0, removeSlot, true);
        }
        std::ostringstream out;
        float actual = GearScore(bot);
        uint32 pieces = CountPvpSetPieces(bot);
        out << "class=" << uint32(bot->GetClass()) << " role=" << uint32(role) << " actualWeightedItemLevel=" << actual << " requested=" << targetScore << " pvpPieces=" << pieces << " requestedPieces=" << requested;
        if (possible < requested)
            out << " limited: no level/class/skill/rank eligible military sets for requested count";
        if (actual < profile.score * profile.options.minFactor || actual > profile.score * profile.options.maxFactor)
            out << " limited: legal slot pool cannot meet score band";
        if (pieces < targetPvp)
            out << " limited: unique/slot requirements prevented requested pieces";
        if (bot->GetLevel() != level)
            out << " ERROR: level invariant violated";
        result = out.str();
    }
    bool EquipPvpTestPieces(Player* player, uint32 count, std::string& result, uint32 quality)
    {
        if (!player || player->IsBot() || !player->IsAlive() || player->IsInCombat() || player->InBattleGround())
        {
            result = "Use this outside combat and battlegrounds on a living real player.";
            return false;
        }
        if (count > 6 || (count && quality != 3 && quality != 4))
        {
            result = "Choose a final total of 0-6 military pieces and blue(3)/epic(4) quality.";
            return false;
        }

        // Keep eligible existing pieces first. The requested count is an absolute
        // final equipped total, not the number of items to add on this click.
        std::map<uint8, ItemPrototype const*> selected;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END && selected.size() < count; ++slot)
        {
            Item* existing = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (existing && Military(existing->GetProto()) && existing->GetProto()->Quality == quality && Eligible(player, existing->GetProto(), true))
                selected[slot] = existing->GetProto();
        }
        std::map<uint8, ItemPrototype const*> candidates;
        if (selected.size() < count)
        {
            for (auto const& pair : sObjectMgr.GetItemPrototypeMap())
            {
                auto const* item = &pair.second;
                if (!Military(item) || item->Quality != quality || !Eligible(player, item, true))
                    continue;
                uint8 slots[4];
                item->GetAllowedEquipSlots(slots, player->GetClass(), player->CanDualWield());
                for (uint8 slot : slots)
                {
                    if (slot >= EQUIPMENT_SLOT_END || !ScoredSlot(slot) || selected.count(slot))
                        continue;
                    uint16 dest;
                    InventoryResult equip = player->CanEquipItem(slot, dest, item, nullptr, true);
                    if (equip != EQUIP_ERR_OK && equip != EQUIP_ERR_CANT_EQUIP_RANK)
                        continue;
                    if (!candidates.count(slot) || candidates[slot]->ItemLevel < item->ItemLevel)
                        candidates[slot] = item;
                }
            }
            for (auto const& pair : candidates)
            {
                if (selected.size() == count)
                    break;
                selected.emplace(pair.first, pair.second);
            }
        }
        if (selected.size() != count)
        {
            result = "Not enough genuine military set pieces meet this character's level/class/race/skill requirements; nothing changed.";
            return false;
        }

        std::vector<uint8> removeSlots;
        uint32 newItems = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            Item* existing = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            auto pick = selected.find(slot);
            bool replacing = pick != selected.end() && (!existing || existing->GetEntry() != pick->second->ItemId);
            bool removing = existing && Military(existing->GetProto()) && pick == selected.end();
            if (replacing)
                ++newItems;
            if (removing)
                removeSlots.push_back(slot);
            if (existing && (replacing || removing) && player->CanUnequipItem(existing->GetPos(), true) != EQUIP_ERR_OK)
            {
                result = "An equipped item cannot be moved to the inventory; nothing changed.";
                return false;
            }
        }
        uint32 requiredSpace = newItems + uint32(removeSlots.size());
        if (OrdinaryFreeSlots(player) < requiredSpace)
        {
            result = "Free " + std::to_string(requiredSpace) + " ordinary bag slots for new/replaced and extra military gear first; nothing changed.";
            return false;
        }

        // Every candidate, affected equipped slot and required bag space has
        // passed preflight before the explicitly authorized honor-rank change.
        uint32 level = player->GetLevel();
        uint8 oldRank = player->GetHonorMgr().GetHighestRank().visualRank;
        for (auto const& pair : selected)
            HonorForItem(player, pair.second);
        for (auto const& pair : selected)
        {
            Item* current = player->GetItemByPos(INVENTORY_SLOT_BAG_0, pair.first);
            if (current && current->GetEntry() == pair.second->ItemId)
                continue;
            Item* item = player->StoreNewItemInInventorySlot(pair.second->ItemId, 1);
            if (!item)
            {
                result = "Inventory changed after preflight; existing gear was retained. Final military count=" + std::to_string(CountPvpSetPieces(player));
                return false;
            }
            player->SwapItem(item->GetPos(), uint16(INVENTORY_SLOT_BAG_0) << 8 | pair.first);
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, pair.first) != item)
            {
                result = "Equip rejected; original equipment retained and new item remains in inventory. Final military count=" + std::to_string(CountPvpSetPieces(player));
                return false;
            }
        }
        for (uint8 slot : removeSlots)
        {
            Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item || !Military(item->GetProto()))
                continue;
            ItemPosCountVec destinations;
            uint8 bagSlot = 0;
            if (player->CanStoreItem(NULL_BAG, NULL_SLOT, destinations, item, bagSlot, false) != EQUIP_ERR_OK || destinations.empty())
            {
                result = "Inventory changed after preflight; extra military gear remains equipped. Final military count=" + std::to_string(CountPvpSetPieces(player));
                return false;
            }
            player->SwapItem(item->GetPos(), destinations.front().pos);
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot) == item)
            {
                result = "Could not move extra military gear; it was retained, not deleted. Final military count=" + std::to_string(CountPvpSetPieces(player));
                return false;
            }
        }
        uint32 actual = CountPvpSetPieces(player);
        if (player->GetLevel() != level || actual != count)
        {
            result = "Final military count verification failed: requested=" + std::to_string(count) + " actual=" + std::to_string(actual) + "; items were retained.";
            return false;
        }
        result = "Final military set pieces=" + std::to_string(actual) + "; replaced/extra gear preserved in inventory; level unchanged; highest honor rank " + std::to_string(oldRank) + "->" + std::to_string(player->GetHonorMgr().GetHighestRank().visualRank);
        return true;
    }

} // namespace BotMatch
