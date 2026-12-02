/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE
 */

#include "AuctionHouseMgr.h"
#include "GameTime.h"
#include "Random.h"

#include <algorithm>
#include <vector>

#include "AuctionHouseBot.h"
#include "AuctionHouseBotCommon.h"
#include "AuctionHouseBotAuctionHouseScript.h"

AHBot_AuctionHouseScript::AHBot_AuctionHouseScript() : AuctionHouseScript("AHBot_AuctionHouseScript", {
    AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_SEND_AUCTION_SUCCESSFUL_MAIL,
    AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_SEND_AUCTION_EXPIRED_MAIL,
    AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_SEND_AUCTION_OUTBIDDED_MAIL,
    AUCTIONHOUSEHOOK_ON_AUCTION_ADD,
    AUCTIONHOUSEHOOK_ON_AUCTION_REMOVE,
    AUCTIONHOUSEHOOK_ON_AUCTION_SUCCESSFUL,
    AUCTIONHOUSEHOOK_ON_AUCTION_EXPIRE,
    AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_UPDATE
})
{

}

void AHBot_AuctionHouseScript::OnBeforeAuctionHouseMgrSendAuctionSuccessfulMail(
    AuctionHouseMgr*,                /*auctionHouseMgr*/
    AuctionEntry*,                   /*auction*/
    Player* owner,
    uint32&,                         /*owner_accId*/
    uint32&,                         /*profit*/
    bool& sendNotification,
    bool& updateAchievementCriteria,
    bool&                            /*sendMail*/)
{
    if (owner && gBotsId.find(owner->GetGUID().GetCounter()) != gBotsId.end())
    {
        sendNotification          = false;
        updateAchievementCriteria = false;
    }
}

void AHBot_AuctionHouseScript::OnBeforeAuctionHouseMgrSendAuctionExpiredMail(
    AuctionHouseMgr*,       /* auctionHouseMgr */
    AuctionEntry*,          /* auction */
    Player* owner,
    uint32&,                /* owner_accId */
    bool& sendNotification,
    bool&                   /* sendMail */)
{
    if (owner && gBotsId.find(owner->GetGUID().GetCounter()) != gBotsId.end())
    {
        sendNotification = false;
    }
}

void AHBot_AuctionHouseScript::OnBeforeAuctionHouseMgrSendAuctionOutbiddedMail(
    AuctionHouseMgr*,      /* auctionHouseMgr */
    AuctionEntry* auction,
    Player* oldBidder,
    uint32&,               /* oldBidder_accId */
    Player* newBidder,
    uint32& newPrice,
    bool&,                 /* sendNotification */
    bool&                  /* sendMail */)
{
    if (oldBidder && !newBidder)
    {
        if (gBotsId.size() > 0)
        {
            //
            // Use a random bot id
            //

            uint32 randBot = urand(0, gBotsId.size() - 1);
            std::set<uint32>::iterator it = gBotsId.begin();
            std::advance(it, randBot);

            oldBidder->GetSession()->SendAuctionBidderNotification(
                (uint32)auction->GetHouseId(),
                auction->Id,
                ObjectGuid::Create<HighGuid::Player>(*it),
                newPrice,
                auction->GetAuctionOutBid(),
                auction->item_template);
        }
    }
}

void AHBot_AuctionHouseScript::OnAuctionAdd(AuctionHouseObject* /*ah*/, AuctionEntry* auction)
{
    //
    // The the configuration for the auction house
    //

    AuctionHouseEntry const* ahEntry = sAuctionMgr->GetAuctionHouseEntryFromHouse(auction->GetHouseId());
    AHBConfig*               config  = gNeutralConfig;

    if (ahEntry)
    {
        if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Alliance)
        {
            config = gAllianceConfig;
        }
        else if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Horde)
        {
            config = gHordeConfig;
        }
    }

    //
    // Consider only those auctions handled by the bots
    //

    if (config->ConsiderOnlyBotAuctions)
    {
        if (gBotsId.find(auction->owner.GetCounter()) == gBotsId.end())
        {
            return;
        }
    }

    //
    // Verify if we can operate on the item
    //

    Item* pItem = sAuctionMgr->GetAItem(auction->item_guid);

    if (!pItem)
    {
        if (config->DebugOut)
        {
            LOG_ERROR("module", "AHBot: Item {} doesn't exist, perhaps bought already?", auction->item_guid.ToString());
        }

        return;
    }

    //
    // Keeps updated the amount of items in the auction
    //

    ItemTemplate const* prototype = sObjectMgr->GetItemTemplate(auction->item_template);

    if (!prototype)
    {
        if (config->DebugOut)
        {
            LOG_ERROR("module", "AHBot: Item template {} doesn't exist for OnAuctionAdd", auction->item_template);
        }
        return;
    }

    if (config->DebugOut)
    {
        LOG_INFO("module", "AHBot: ah={}, item={}, count={}", auction->GetHouseId(), auction->item_template, config->GetItemCounts(prototype->Quality));
    }

    config->IncItemCounts(prototype->Class, prototype->Quality);
}

void AHBot_AuctionHouseScript::OnAuctionRemove(AuctionHouseObject* /*ah*/, AuctionEntry* auction)
{
    //
    // Get the configuration for the auction house
    //

    AuctionHouseEntry const* ahEntry = sAuctionMgr->GetAuctionHouseEntryFromHouse(auction->GetHouseId());
    AHBConfig*               config  = gNeutralConfig;

    if (ahEntry)
    {
        if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Alliance)
        {
            config = gAllianceConfig;
        }
        else if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Horde)
        {
            config = gHordeConfig;
        }
    }

    //
    // Consider only those auctions handled by the bots
    //

    if (config->ConsiderOnlyBotAuctions)
    {
        if (gBotsId.find(auction->owner.GetCounter()) == gBotsId.end())
        {
            return;
        }
    }

    //
    // Decrements
    //
    // Note: We don't check if the item exists because RemoveAItem() may have already
    // been called before this hook (see AuctionHouseMgr.cpp line 542-543).
    // We only need the item_template from the auction entry to decrement counts.
    //

    ItemTemplate const* prototype = sObjectMgr->GetItemTemplate(auction->item_template);

    if (!prototype)
    {
        if (config->DebugOut)
        {
            LOG_ERROR("module", "AHBot: Item template {} doesn't exist for OnAuctionRemove", auction->item_template);
        }
        return;
    }

    if (config->DebugOut)
    {
        LOG_INFO("module", "AHBot: ah={}, item={}, count={}", auction->GetHouseId(), auction->item_template, config->GetItemCounts(prototype->Quality));
    }

    config->DecItemCounts(prototype->Class, prototype->Quality);
}

void AHBot_AuctionHouseScript::OnAuctionSuccessful(AuctionHouseObject* /*ah*/, AuctionEntry* auction)
{
    // 
    // Get the configuration for the auction house
    // 

    AuctionHouseEntry const* ahEntry = sAuctionMgr->GetAuctionHouseEntryFromHouse(auction->GetHouseId());
    AHBConfig*               config  = gNeutralConfig;

    if (ahEntry)
    {
        if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Alliance)
        {
            config = gAllianceConfig;
        }
        else if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Horde)
        {
            config = gHordeConfig;
        }
    }

    // 
    // If the auction has been won, it means that it has been accepted by the market.
    // Use the buyout as a reference since the price for the bid is downgraded during selling.
    // 

    config->UpdateItemStats(auction->item_template, auction->itemCount, auction->buyout);
}

void AHBot_AuctionHouseScript::OnAuctionExpire(AuctionHouseObject* /*ah*/, AuctionEntry* auction)
{
    // 
    // Get the configuration for the auction house
    // 

    AuctionHouseEntry const* ahEntry = sAuctionMgr->GetAuctionHouseEntryFromHouse(auction->GetHouseId());
    AHBConfig*               config  = gNeutralConfig;

    if (ahEntry)
    {
        if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Alliance)
        {
            config = gAllianceConfig;
        }
        else if (AuctionHouseId(ahEntry->houseId) == AuctionHouseId::Horde)
        {
            config = gHordeConfig;
        }
    }

    // 
    // If the auction expired, then it means that the bid was unwanted by the market.
    // Bid price is usually less or equal to the buyout, so this likely will bring the price down.
    // 

    config->UpdateItemStats(auction->item_template, auction->itemCount, auction->bid);
}

void AHBot_AuctionHouseScript::OnBeforeAuctionHouseMgrUpdate()
{
    //
    // For every registered bot, perform an update, in a different order each
    // time. gBots is a std::set of pointers, so iteration order is fixed for
    // the process lifetime. Every seller reads the same house count and tops
    // the house up towards maxitems; with a fixed order the first seller takes
    // the whole deficit and the last ones usually find nothing to do. Shuffling
    // spreads the listings across all seller characters; it is a no-op with one.
    //

    std::vector<AuctionHouseBot*> bots(gBots.begin(), gBots.end());
    std::shuffle(bots.begin(), bots.end(), RandomEngine::Instance());

    for (AuctionHouseBot* bot: bots)
    {
        bot->Update();
    }
}
