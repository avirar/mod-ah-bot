/*
 * Copyright (C) 2008-2010 Trinity <http://www.trinitycore.org/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "AuctionHouseMgr.h"
#include "Common.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "QueryResult.h"
#include "WorldSession.h"

#include "AuctionHouseBotCommon.h"
#include "AuctionHouseBotConfig.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>

using namespace std;

//
// Maps a (class, quality) pair to a bin index (TG bins: 0..6 + 14, Items bins: 7..13 + 15).
// Quality is not bound by ITEM_QUALITY_ARTIFACT anymore: heirloom (max quality) is supported.
//
static uint32 AHBBinIndexForQuality(uint32 cls, uint32 quality)
{
    bool tg = cls == ITEM_CLASS_TRADE_GOODS;
    if (quality == ITEM_QUALITY_HEIRLOOM)
        return tg ? AHB_HEIRLOOM_TG : AHB_HEIRLOOM_I;
    return tg ? quality : quality + 7;
}

AHBConfig::AHBConfig()
{
    Reset();
}

AHBConfig::AHBConfig(uint32 ahid)
{
    Reset();

    AHID = ahid;

    switch (ahid)
    {
    case 2:
        AHFID = 55;  // Alliance
        break;

    case 6:
        AHFID = 29;  // Horde
        break;

    case 7:
        AHFID = 120; // Neutral
        break;

    default:
        AHFID = 120; // Neutral
        break;
    }
}

AHBConfig::AHBConfig(uint32 ahid, AHBConfig* conf)
{
    Reset();

    // 
    // Ids
    // 

    AHID = ahid;

    switch (ahid)
    {
    case 2:
        AHFID = 55;  // Alliance
        break;

    case 6:
        AHFID = 29;  // Horde
        break;

    case 7:
        AHFID = 120; // Neutral
        break;

    default:
        AHFID = 120; // Neutral
        break;
    }

    //
    // Copy the private values
    //

    minItems                       = conf->minItems;
    maxItems                       = conf->maxItems;
    percentGreyTradeGoods          = conf->percentGreyTradeGoods;
    percentWhiteTradeGoods         = conf->percentWhiteTradeGoods;
    percentGreenTradeGoods         = conf->percentGreenTradeGoods;
    percentBlueTradeGoods          = conf->percentBlueTradeGoods;
    percentPurpleTradeGoods        = conf->percentPurpleTradeGoods;
    percentOrangeTradeGoods        = conf->percentOrangeTradeGoods;
    percentYellowTradeGoods        = conf->percentYellowTradeGoods;
    percentGreyItems               = conf->percentGreyItems;
    percentWhiteItems              = conf->percentWhiteItems;
    percentGreenItems              = conf->percentGreenItems;
    percentBlueItems               = conf->percentBlueItems;
    percentPurpleItems             = conf->percentPurpleItems;
    percentOrangeItems             = conf->percentOrangeItems;
    percentYellowItems             = conf->percentYellowItems;
    minPriceGrey                   = conf->minPriceGrey;
    maxPriceGrey                   = conf->maxPriceGrey;
    minBidPriceGrey                = conf->minBidPriceGrey;
    maxBidPriceGrey                = conf->maxBidPriceGrey;
    maxStackGrey                   = conf->maxStackGrey;
    maxPriceWhite                  = conf->maxPriceWhite;
    minBidPriceWhite               = conf->minBidPriceWhite;
    maxBidPriceWhite               = conf->maxBidPriceWhite;
    maxStackWhite                  = conf->maxStackWhite;
    minPriceGreen                  = conf->minPriceGreen;
    maxPriceGreen                  = conf->maxPriceGreen;
    minBidPriceGreen               = conf->minBidPriceGreen;
    maxBidPriceGreen               = conf->maxBidPriceGreen;
    maxStackGreen                  = conf->maxStackGreen;
    minPriceBlue                   = conf->minPriceBlue;
    maxPriceBlue                   = conf->maxPriceBlue;
    minBidPriceBlue                = conf->minBidPriceBlue;
    maxBidPriceBlue                = conf->maxBidPriceBlue;
    maxStackBlue                   = conf->maxStackBlue;
    minPricePurple                 = conf->minPricePurple;
    maxPricePurple                 = conf->maxPricePurple;
    minBidPricePurple              = conf->minBidPricePurple;
    maxBidPricePurple              = conf->maxBidPricePurple;
    maxStackPurple                 = conf->maxStackPurple;
    minPriceOrange                 = conf->minPriceOrange;
    maxPriceOrange                 = conf->maxPriceOrange;
    minBidPriceOrange              = conf->minBidPriceOrange;
    maxBidPriceOrange              = conf->maxBidPriceOrange;
    maxStackOrange                 = conf->maxStackOrange;
    minPriceYellow                 = conf->minPriceYellow;
    maxPriceYellow                 = conf->maxPriceYellow;
    minBidPriceYellow              = conf->minBidPriceYellow;
    maxBidPriceYellow              = conf->maxBidPriceYellow;
    maxStackYellow                 = conf->maxStackYellow;
    buyerPriceGrey                 = conf->buyerPriceGrey;
    buyerPriceWhite                = conf->buyerPriceWhite;
    buyerPriceGreen                = conf->buyerPriceGreen;
    buyerPriceBlue                 = conf->buyerPriceBlue;
    buyerPricePurple               = conf->buyerPricePurple;
    buyerPriceOrange               = conf->buyerPriceOrange;
    buyerPriceYellow               = conf->buyerPriceYellow;
    buyerBiddingInterval           = conf->buyerBiddingInterval;
    buyerBidsPerInterval           = conf->buyerBidsPerInterval;

    // This part is acquired thorugh initialization
    //
    // greytgp                        = conf->greytgp;
    // whitetgp                       = conf->whitetgp;
    // greentgp                       = conf->greentgp;
    // bluetgp                        = conf->bluetgp;
    // purpletgp                      = conf->purpletgp;
    // orangetgp                      = conf->orangetgp;
    // yellowtgp                      = conf->yellowtgp;
    // greyip                         = conf->greyip;
    // whiteip                        = conf->whiteip;
    // greenip                        = conf->greenip;
    // blueip                         = conf->blueip;
    // purpleip                       = conf->purpleip;
    // orangeip                       = conf->orangeip;
    // yellowip                       = conf->yellowip;
    // greyTGoods                     = conf->greyTGoods;
    // whiteTGoods                    = conf->whiteTGoods;
    // greenTGoods                    = conf->greenTGoods;
    // blueTGoods                     = conf->blueTGoods;
    // purpleTGoods                   = conf->purpleTGoods;
    // orangeTGoods                   = conf->orangeTGoods;
    // yellowTGoods                   = conf->yellowTGoods;
    // greyItems                      = conf->greyItems;
    // whiteItems                     = conf->whiteItems;
    // greenItems                     = conf->greenItems;
    // blueItems                      = conf->blueItems;
    // purpleItems                    = conf->purpleItems;
    // orangeItems                    = conf->orangeItems;
    // yellowItems                    = conf->yellowItems;

    //
    // Copy the public properties
    //

    DebugOut                       = conf->DebugOut;
    DebugOutConfig                 = conf->DebugOutConfig;
    DebugOutFilters                = conf->DebugOutFilters;
    DebugOutBuyer                  = conf->DebugOutBuyer;
    DebugOutSeller                 = conf->DebugOutSeller;
    Timing                         = conf->Timing;
    TraceSeller                    = conf->TraceSeller;
    TraceBuyer                     = conf->TraceBuyer;
    AHBSeller                      = conf->AHBSeller;
    AHBBuyer                       = conf->AHBBuyer;
    BuyMethod                      = conf->BuyMethod;
    SellMethod                     = conf->SellMethod;
    ConsiderOnlyBotAuctions        = conf->ConsiderOnlyBotAuctions;
    SellZeroPriceItems             = conf->SellZeroPriceItems;
    ItemsPerCycle                  = conf->ItemsPerCycle;
    DuplicatesCount                = conf->DuplicatesCount;
    ElapsingTimeClass              = conf->ElapsingTimeClass;
    DivisibleStacks                = conf->DivisibleStacks;
    TradeGoodsFullStack            = conf->TradeGoodsFullStack;
    TradeGoodsFullStackMaxQuality  = conf->TradeGoodsFullStackMaxQuality;
    TradeGoodsFullStackMax         = conf->TradeGoodsFullStackMax;
    TradeGoodsFullStackMaxUncommon = conf->TradeGoodsFullStackMaxUncommon;
    PriceMultiplierPercentByItemID = conf->PriceMultiplierPercentByItemID;


    //
    // Copy the sets
    //

    NpcItems.clear();
    for (uint32 id: conf->NpcItems)
    {
        NpcItems.insert(id);
    }

    LootItems.clear();
    for (uint32 id: conf->LootItems)
    {
        LootItems.insert(id);
    }

    ProfessionItems.clear();
    for (uint32 id: conf->ProfessionItems)
    {
        ProfessionItems.insert(id);
    }

    QuestItemItems.clear();
    for (uint32 id: conf->QuestItemItems)
    {
        QuestItemItems.insert(id);
    }

    AchievementItems.clear();
    for (uint32 id: conf->AchievementItems)
    {
        AchievementItems.insert(id);
    }

    SellerWhiteList.clear();
    for (uint32 id: conf->SellerWhiteList)
    {
        SellerWhiteList.insert(id);
    }

    //
    // Bins for trade goods
    //
    
    GreyTradeGoodsBin = conf->GreyTradeGoodsBin;
    WhiteTradeGoodsBin = conf->WhiteTradeGoodsBin;
    GreenTradeGoodsBin = conf->GreenTradeGoodsBin;
    BlueTradeGoodsBin = conf->BlueTradeGoodsBin;
    PurpleTradeGoodsBin = conf->PurpleTradeGoodsBin;
    OrangeTradeGoodsBin = conf->OrangeTradeGoodsBin;
    YellowTradeGoodsBin = conf->YellowTradeGoodsBin;
    HeirloomTradeGoodsBin = conf->HeirloomTradeGoodsBin;

    //
    // Bins for items
    //
    
    GreyItemsBin = conf->GreyItemsBin;
    WhiteItemsBin = conf->WhiteItemsBin;
    GreenItemsBin = conf->GreenItemsBin;
    BlueItemsBin = conf->BlueItemsBin;
    PurpleItemsBin = conf->PurpleItemsBin;
    OrangeItemsBin = conf->OrangeItemsBin;
    YellowItemsBin = conf->YellowItemsBin;
    HeirloomItemsBin = conf->HeirloomItemsBin;

}

AHBConfig::~AHBConfig()
{
}

void AHBConfig::Reset()
{
    //
    // Private variables
    //

    AHID                           = 0;
    AHFID                          = 0;

    minItems                       = 0;
    maxItems                       = 0;

    percentGreyTradeGoods          = 0;
    percentWhiteTradeGoods         = 0;
    percentGreenTradeGoods         = 0;
    percentBlueTradeGoods          = 0;
    percentPurpleTradeGoods        = 0;
    percentOrangeTradeGoods        = 0;
    percentYellowTradeGoods        = 0;

    percentGreyItems               = 0;
    percentWhiteItems              = 0;
    percentGreenItems              = 0;
    percentBlueItems               = 0;
    percentPurpleItems             = 0;
    percentOrangeItems             = 0;
    percentYellowItems             = 0;

    minPriceGrey                   = 0;
    maxPriceGrey                   = 0;
    minBidPriceGrey                = 0;
    maxBidPriceGrey                = 0;
    maxStackGrey                   = 0;

    minPriceWhite                  = 0;
    maxPriceWhite                  = 0;
    minBidPriceWhite               = 0;
    maxBidPriceWhite               = 0;
    maxStackWhite                  = 0;

    minPriceGreen                  = 0;
    maxPriceGreen                  = 0;
    minBidPriceGreen               = 0;
    maxBidPriceGreen               = 0;
    maxStackGreen                  = 0;

    minPriceBlue                   = 0;
    maxPriceBlue                   = 0;
    minBidPriceBlue                = 0;
    maxBidPriceBlue                = 0;
    maxStackBlue                   = 0;

    minPricePurple                 = 0;
    maxPricePurple                 = 0;
    minBidPricePurple              = 0;
    maxBidPricePurple              = 0;
    maxStackPurple                 = 0;

    minPriceOrange                 = 0;
    maxPriceOrange                 = 0;
    minBidPriceOrange              = 0;
    maxBidPriceOrange              = 0;
    maxStackOrange                 = 0;

    minPriceYellow                 = 0;
    maxPriceYellow                 = 0;
    minBidPriceYellow              = 0;
    maxBidPriceYellow              = 0;
    maxStackYellow                 = 0;

    buyerPriceGrey                 = 0;
    buyerPriceWhite                = 0;
    buyerPriceGreen                = 0;
    buyerPriceBlue                 = 0;
    buyerPricePurple               = 0;
    buyerPriceOrange               = 0;
    buyerPriceYellow               = 0;

    buyerBiddingInterval           = 0;
    buyerBidsPerInterval           = 0;

    greytgp                        = 0;
    whitetgp                       = 0;
    greentgp                       = 0;
    bluetgp                        = 0;
    purpletgp                      = 0;
    orangetgp                      = 0;
    yellowtgp                      = 0;

    greyip                         = 0;
    whiteip                        = 0;
    greenip                        = 0;
    blueip                         = 0;
    purpleip                       = 0;
    orangeip                       = 0;
    yellowip                       = 0;

    greyTGoods                     = 0;
    whiteTGoods                    = 0;
    greenTGoods                    = 0;
    blueTGoods                     = 0;
    purpleTGoods                   = 0;
    orangeTGoods                   = 0;
    yellowTGoods                   = 0;
    heirloomTGoods                 = 0;

    greyItems                      = 0;
    whiteItems                     = 0;
    greenItems                     = 0;
    blueItems                      = 0;
    purpleItems                    = 0;
    orangeItems                    = 0;
    yellowItems                    = 0;
    heirloomItems                  = 0;

    //
    // Public properties
    //

    DebugOut                       = false;
    DebugOutConfig                 = false;
    DebugOutFilters                = false;
    DebugOutBuyer                  = false;
    DebugOutSeller                 = false;
    Timing                         = false;

    TraceSeller                    = false;
    TraceBuyer                     = false;

    AHBSeller                      = false;
    AHBBuyer                       = false;

    BuyMethod                      = false;
    SellMethod                     = false;
    SellAtMarketPrice              = false;
    ConsiderOnlyBotAuctions        = false;
    SellZeroPriceItems             = false;
    ItemsPerCycle                  = 200;

    DuplicatesCount                = 0;
    ElapsingTimeClass              = 1;
    DivisibleStacks                = false;
    TradeGoodsFullStack            = false;
    TradeGoodsFullStackMaxQuality  = 1;
    TradeGoodsFullStackMax         = 0;
    TradeGoodsFullStackMaxUncommon = 0;
    PriceMultiplierPercentByItemID.clear();

    //
    // Sets
    //

    NpcItems.clear();
    LootItems.clear();
    ProfessionItems.clear();
    QuestItemItems.clear();
    AchievementItems.clear();
    SellerWhiteList.clear();

    GreyTradeGoodsBin.clear();
    WhiteTradeGoodsBin.clear();
    GreenTradeGoodsBin.clear();
    BlueTradeGoodsBin.clear();
    PurpleTradeGoodsBin.clear();
    OrangeTradeGoodsBin.clear();
    YellowTradeGoodsBin.clear();
    HeirloomTradeGoodsBin.clear();

    GreyItemsBin.clear();
    WhiteItemsBin.clear();
    GreenItemsBin.clear();
    BlueItemsBin.clear();
    PurpleItemsBin.clear();
    OrangeItemsBin.clear();
    YellowItemsBin.clear();
    HeirloomItemsBin.clear();

    GreyTradeGoodsSet.clear();
    WhiteTradeGoodsSet.clear();
    GreenTradeGoodsSet.clear();
    BlueTradeGoodsSet.clear();
    PurpleTradeGoodsSet.clear();
    OrangeTradeGoodsSet.clear();
    YellowTradeGoodsSet.clear();
    HeirloomTradeGoodsSet.clear();

    GreyItemsSet.clear();
    WhiteItemsSet.clear();
    GreenItemsSet.clear();
    BlueItemsSet.clear();
    PurpleItemsSet.clear();
    OrangeItemsSet.clear();
    YellowItemsSet.clear();
    HeirloomItemsSet.clear();


    itemsCount.clear();
    itemsSum.clear();
    itemsPrice.clear();
}

uint32 AHBConfig::GetAHID()
{
    return AHID;
}

uint32 AHBConfig::GetAHFID()
{
    return AHFID;
}

void AHBConfig::SetMinItems(uint32 value)
{
    minItems = value;
}

uint32 AHBConfig::GetMinItems()
{
    if ((minItems == 0) && (maxItems))
    {
        return maxItems;
    }
    else if ((maxItems) && (minItems > maxItems))
    {
        return maxItems;
    }
    else
    {
        return minItems;
    }
}

void AHBConfig::SetMaxItems(uint32 value)
{
    maxItems = value;
    // CalculatePercents() needs to be called, but only if
    // SetPercentages() has been called at least once already.
}

uint32 AHBConfig::GetMaxItems()
{
    return maxItems;
}

void AHBConfig::SetPercentages(
    uint32 greytg,
    uint32 whitetg,
    uint32 greentg,
    uint32 bluetg,
    uint32 purpletg,
    uint32 orangetg,
    uint32 yellowtg,
    uint32 greyi,
    uint32 whitei,
    uint32 greeni,
    uint32 bluei,
    uint32 purplei,
    uint32 orangei,
    uint32 yellowi)
{
    uint32 totalPercent =
        greytg +
        whitetg +
        greentg +
        bluetg +
        purpletg +
        orangetg +
        yellowtg +
        greyi +
        whitei +
        greeni +
        bluei +
        purplei +
        orangei +
        yellowi;

    if (totalPercent == 0)
    {
        maxItems = 0;
    }
    else if (totalPercent != 100)
    {
        greytg   = 0;
        whitetg  = 27;
        greentg  = 12;
        bluetg   = 10;
        purpletg = 1;
        orangetg = 0;
        yellowtg = 0;

        greyi    = 0;
        whitei   = 10;
        greeni   = 30;
        bluei    = 8;
        purplei  = 2;
        orangei  = 0;
        yellowi  = 0;
    }

    percentGreyTradeGoods   = greytg;
    percentWhiteTradeGoods  = whitetg;
    percentGreenTradeGoods  = greentg;
    percentBlueTradeGoods   = bluetg;
    percentPurpleTradeGoods = purpletg;
    percentOrangeTradeGoods = orangetg;
    percentYellowTradeGoods = yellowtg;
    percentGreyItems        = greyi;
    percentWhiteItems       = whitei;
    percentGreenItems       = greeni;
    percentBlueItems        = bluei;
    percentPurpleItems      = purplei;
    percentOrangeItems      = orangei;
    percentYellowItems      = yellowi;

    CalculatePercents();
}

uint32 AHBConfig::GetPercentages(uint32 color)
{
    switch (color)
    {
    case AHB_GREY_TG:
        return percentGreyTradeGoods;
        break;

    case AHB_WHITE_TG:
        return percentWhiteTradeGoods;
        break;

    case AHB_GREEN_TG:
        return percentGreenTradeGoods;
        break;

    case AHB_BLUE_TG:
        return percentBlueTradeGoods;
        break;

    case AHB_PURPLE_TG:
        return percentPurpleTradeGoods;
        break;

    case AHB_ORANGE_TG:
        return percentOrangeTradeGoods;
        break;

    case AHB_YELLOW_TG:
        return percentYellowTradeGoods;
        break;

    case AHB_HEIRLOOM_TG:
        return percentYellowTradeGoods;
        break;

    case AHB_GREY_I:
        return percentGreyItems;
        break;

    case AHB_WHITE_I:
        return percentWhiteItems;
        break;

    case AHB_GREEN_I:
        return percentGreenItems;
        break;

    case AHB_BLUE_I:
        return percentBlueItems;
        break;

    case AHB_PURPLE_I:
        return percentPurpleItems;
        break;

    case AHB_ORANGE_I:
        return percentOrangeItems;
        break;

    case AHB_YELLOW_I:
        return percentYellowItems;
        break;

    case AHB_HEIRLOOM_I:
        return percentYellowItems;
        break;

    default:
        return 0;
        break;
    }
}

void AHBConfig::SetMinPrice(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        minPriceGrey = value;
        break;

    case AHB_WHITE:
        minPriceWhite = value;
        break;

    case AHB_GREEN:
        minPriceGreen = value;
        break;

    case AHB_BLUE:
        minPriceBlue = value;
        break;

    case AHB_PURPLE:
        minPricePurple = value;
        break;

    case AHB_ORANGE:
        minPriceOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        minPriceYellow = value;
        break;

    default:
        break;
    }
}

uint32 AHBConfig::GetMinPrice(uint32 color)
{
    switch (color)
    {
    case AHB_GREY:
    {
        if (minPriceGrey == 0)
        {
            return 100;
        }
        else if (minPriceGrey > maxPriceGrey)
        {
            return maxPriceGrey;
        }
        else
        {
            return minPriceGrey;
        }

        break;
    }

    case AHB_WHITE:
    {
        if (minPriceWhite == 0)
        {
            return 150;
        }
        else if (minPriceWhite > maxPriceWhite)
        {
            return maxPriceWhite;
        }
        else
        {
            return minPriceWhite;
        }

        break;
    }

    case AHB_GREEN:
    {
        if (minPriceGreen == 0)
        {
            return 200;
        }
        else if (minPriceGreen > maxPriceGreen)
        {
            return maxPriceGreen;
        }
        else
        {
            return minPriceGreen;
        }

        break;
    }

    case AHB_BLUE:
    {
        if (minPriceBlue == 0)
        {
            return 250;
        }
        else if (minPriceBlue > maxPriceBlue)
        {
            return maxPriceBlue;
        }
        else
        {
            return minPriceBlue;
        }

        break;
    }

    case AHB_PURPLE:
    {
        if (minPricePurple == 0)
        {
            return 300;
        }
        else if (minPricePurple > maxPricePurple)
        {
            return maxPricePurple;
        }
        else
        {
            return minPricePurple;
        }

        break;
    }

    case AHB_ORANGE:
    {
        if (minPriceOrange == 0)
        {
            return 400;
        }
        else if (minPriceOrange > maxPriceOrange)
        {
            return maxPriceOrange;
        }
        else
        {
            return minPriceOrange;
        }

        break;
    }

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
    {
        if (minPriceYellow == 0)
        {
            return 500;
        }
        else if (minPriceYellow > maxPriceYellow)
        {
            return maxPriceYellow;
        }
        else
        {
            return minPriceYellow;
        }

        break;
    }

    default:
        return 0;
    }
}

void AHBConfig::SetMaxPrice(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        maxPriceGrey = value;
        break;

    case AHB_WHITE:
        maxPriceWhite = value;
        break;

    case AHB_GREEN:
        maxPriceGreen = value;
        break;

    case AHB_BLUE:
        maxPriceBlue = value;
        break;

    case AHB_PURPLE:
        maxPricePurple = value;
        break;

    case AHB_ORANGE:
        maxPriceOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        maxPriceYellow = value;
        break;

    default:
        break;
    }
}

uint32 AHBConfig::GetMaxPrice(uint32 color)
{
    switch (color)
    {
    case AHB_GREY:
    {
        if (maxPriceGrey == 0)
        {
            return 150;
        }
        else
        {
            return maxPriceGrey;
        }

        break;
    }

    case AHB_WHITE:
    {
        if (maxPriceWhite == 0)
        {
            return 250;
        }
        else
        {
            return maxPriceWhite;
        }

        break;
    }

    case AHB_GREEN:
    {
        if (maxPriceGreen == 0)
        {
            return 300;
        }
        else
        {
            return maxPriceGreen;
        }

        break;
    }

    case AHB_BLUE:
    {
        if (maxPriceBlue == 0)
        {
            return 350;
        }
        else
        {
            return maxPriceBlue;
        }

        break;
    }

    case AHB_PURPLE:
    {
        if (maxPricePurple == 0)
        {
            return 450;
        }
        else
        {
            return maxPricePurple;
        }

        break;
    }

    case AHB_ORANGE:
    {
        if (maxPriceOrange == 0)
        {
            return 550;
        }
        else
        {
            return maxPriceOrange;
        }

        break;
    }

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
    {
        if (maxPriceYellow == 0)
        {
            return 650;
        }
        else
        {
            return maxPriceYellow;
        }

        break;
    }

    default:
        return 0;

    }
}

void AHBConfig::SetMinBidPrice(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        minBidPriceGrey = value;
        break;

    case AHB_WHITE:
        minBidPriceWhite = value;
        break;

    case AHB_GREEN:
        minBidPriceGreen = value;
        break;

    case AHB_BLUE:
        minBidPriceBlue = value;
        break;

    case AHB_PURPLE:
        minBidPricePurple = value;
        break;

    case AHB_ORANGE:
        minBidPriceOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        minBidPriceYellow = value;
        break;

    default:
        break;
    }
}

uint32 AHBConfig::GetMinBidPrice(uint32 color)
{
    switch (color)
    {
    case AHB_GREY:
    {
        if (minBidPriceGrey > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceGrey;
        }

        break;
    }

    case AHB_WHITE:
    {
        if (minBidPriceWhite > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceWhite;
        }

        break;
    }

    case AHB_GREEN:
    {
        if (minBidPriceGreen > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceGreen;
        }

        break;
    }

    case AHB_BLUE:
    {
        if (minBidPriceBlue > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceBlue;
        }

        break;
    }

    case AHB_PURPLE:
    {
        if (minBidPricePurple > 100)
        {
            return 100;
        }
        else
        {
            return minBidPricePurple;
        }

        break;
    }

    case AHB_ORANGE:
    {
        if (minBidPriceOrange > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceOrange;
        }

        break;
    }

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
    {
        if (minBidPriceYellow > 100)
        {
            return 100;
        }
        else
        {
            return minBidPriceYellow;
        }

        break;
    }

    default:
        return 0;
    }
}

void AHBConfig::SetMaxBidPrice(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        maxBidPriceGrey = value;
        break;

    case AHB_WHITE:
        maxBidPriceWhite = value;
        break;

    case AHB_GREEN:
        maxBidPriceGreen = value;
        break;

    case AHB_BLUE:
        maxBidPriceBlue = value;
        break;

    case AHB_PURPLE:
        maxBidPricePurple = value;
        break;

    case AHB_ORANGE:
        maxBidPriceOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        maxBidPriceYellow = value;
        break;

    default:
        break;
    }

}
uint32 AHBConfig::GetMaxBidPrice(uint32 color)
{
    switch (color)
    {
    case AHB_GREY:
    {
        if (maxBidPriceGrey > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceGrey;
        }

        break;
    }

    case AHB_WHITE:
    {
        if (maxBidPriceWhite > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceWhite;
        }

        break;
    }

    case AHB_GREEN:
    {
        if (maxBidPriceGreen > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceGreen;
        }

        break;
    }

    case AHB_BLUE:
    {
        if (maxBidPriceBlue > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceBlue;
        }

        break;
    }

    case AHB_PURPLE:
    {
        if (maxBidPricePurple > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPricePurple;
        }

        break;
    }

    case AHB_ORANGE:
    {
        if (maxBidPriceOrange > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceOrange;
        }

        break;
    }

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
    {
        if (maxBidPriceYellow > 100)
        {
            return 100;
        }
        else
        {
            return maxBidPriceYellow;
        }

        break;
    }

    default:
        return 0;
    }
}

void AHBConfig::SetMaxStack(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        maxStackGrey = value;
        break;

    case AHB_WHITE:
        maxStackWhite = value;
        break;

    case AHB_GREEN:
        maxStackGreen = value;
        break;

    case AHB_BLUE:
        maxStackBlue = value;
        break;

    case AHB_PURPLE:
        maxStackPurple = value;
        break;

    case AHB_ORANGE:
        maxStackOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        maxStackYellow = value;
        break;

    default:
        break;
    }
}

uint32 AHBConfig::GetMaxStack(uint32 quality)
{
    switch (quality)
    {
        case ITEM_QUALITY_POOR:      return maxStackGrey;
        case ITEM_QUALITY_NORMAL:    return maxStackWhite;
        case ITEM_QUALITY_UNCOMMON:  return maxStackGreen;
        case ITEM_QUALITY_RARE:      return maxStackBlue;
        case ITEM_QUALITY_EPIC:      return maxStackPurple;
        case ITEM_QUALITY_LEGENDARY: return maxStackOrange;
        case ITEM_QUALITY_ARTIFACT:  return maxStackYellow;
        case ITEM_QUALITY_HEIRLOOM:  return maxStackYellow;
        default:                     return 1;
    }
}


void AHBConfig::SetBuyerPrice(uint32 color, uint32 value)
{
    switch (color)
    {
    case AHB_GREY:
        buyerPriceGrey = value;
        break;

    case AHB_WHITE:
        buyerPriceWhite = value;
        break;

    case AHB_GREEN:
        buyerPriceGreen = value;
        break;

    case AHB_BLUE:
        buyerPriceBlue = value;
        break;

    case AHB_PURPLE:
        buyerPricePurple = value;
        break;

    case AHB_ORANGE:
        buyerPriceOrange = value;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        buyerPriceYellow = value;
        break;

    default:
        break;
    }
}

uint32 AHBConfig::GetBuyerPrice(uint32 color)
{
    switch (color)
    {
    case AHB_GREY:
        return buyerPriceGrey;
        break;

    case AHB_WHITE:
        return buyerPriceWhite;
        break;

    case AHB_GREEN:
        return buyerPriceGreen;
        break;

    case AHB_BLUE:
        return buyerPriceBlue;
        break;

    case AHB_PURPLE:
        return buyerPricePurple;
        break;

    case AHB_ORANGE:
        return buyerPriceOrange;
        break;

    case AHB_YELLOW:
    case AHB_HEIRLOOM:
        return buyerPriceYellow;
        break;

    default:
        return 0;
        break;
    }
}

void AHBConfig::SetBiddingInterval(uint32 value)
{
    buyerBiddingInterval = value;
}

uint32 AHBConfig::GetBiddingInterval()
{
    return buyerBiddingInterval;
}

void AHBConfig::CalculatePercents()
{
    //
    // Use the percent values to setup the maximum amount of items per category
    // to be sold in the market
    //

    greytgp   = (uint32)(((double)percentGreyTradeGoods / 100.0) * maxItems);
    whitetgp  = (uint32)(((double)percentWhiteTradeGoods / 100.0) * maxItems);
    greentgp  = (uint32)(((double)percentGreenTradeGoods / 100.0) * maxItems);
    bluetgp   = (uint32)(((double)percentBlueTradeGoods / 100.0) * maxItems);
    purpletgp = (uint32)(((double)percentPurpleTradeGoods / 100.0) * maxItems);
    orangetgp = (uint32)(((double)percentOrangeTradeGoods / 100.0) * maxItems);
    yellowtgp = (uint32)(((double)percentYellowTradeGoods / 100.0) * maxItems);

    greyip    = (uint32)(((double)percentGreyItems / 100.0) * maxItems);
    whiteip   = (uint32)(((double)percentWhiteItems / 100.0) * maxItems);
    greenip   = (uint32)(((double)percentGreenItems / 100.0) * maxItems);
    blueip    = (uint32)(((double)percentBlueItems / 100.0) * maxItems);
    purpleip  = (uint32)(((double)percentPurpleItems / 100.0) * maxItems);
    orangeip  = (uint32)(((double)percentOrangeItems / 100.0) * maxItems);
    yellowip  = (uint32)(((double)percentYellowItems / 100.0) * maxItems);

    uint32 total =
        greytgp +
        whitetgp +
        greentgp +
        bluetgp +
        purpletgp +
        orangetgp +
        yellowtgp +
        greyip +
        whiteip +
        greenip +
        blueip +
        purpleip +
        orangeip +
        yellowip;

    int32 diff = (maxItems - total);

    if (diff < 0)
    {
        if ((whiteip - diff) > 0)
        {
            whiteip -= diff;
        }
        else if ((greenip - diff) > 0)
        {
            greenip -= diff;
        }
    }
}

uint32 AHBConfig::GetMaximum(uint32 color)
{
    switch (color)
    {
        case AHB_GREY_TG:   return greytgp;
        case AHB_WHITE_TG:  return whitetgp;
        case AHB_GREEN_TG:  return greentgp;
        case AHB_BLUE_TG:   return bluetgp;
        case AHB_PURPLE_TG: return purpletgp;
        case AHB_ORANGE_TG: return orangetgp;
        case AHB_YELLOW_TG: return yellowtgp;
        case AHB_HEIRLOOM_TG: return yellowtgp;

        case AHB_GREY_I:    return greyip;
        case AHB_WHITE_I:   return whiteip;
        case AHB_GREEN_I:   return greenip;
        case AHB_BLUE_I:    return blueip;
        case AHB_PURPLE_I:  return purpleip;
        case AHB_ORANGE_I:  return orangeip;
        case AHB_YELLOW_I:  return yellowip;
        case AHB_HEIRLOOM_I: return yellowip;

        default:            return 0;
    }
}

void AHBConfig::DecItemCounts(uint32 Class, uint32 Quality)
{
    DecItemCounts(AHBBinIndexForQuality(Class, Quality));
}

void AHBConfig::DecItemCounts(uint32 color)
{
    switch (color)
    {
    case AHB_GREY_TG:
        --greyTGoods;
        break;

    case AHB_WHITE_TG:
        --whiteTGoods;
        break;

    case AHB_GREEN_TG:
        --greenTGoods;
        break;

    case AHB_BLUE_TG:
        --blueTGoods;
        break;

    case AHB_PURPLE_TG:
        --purpleTGoods;
        break;

    case AHB_ORANGE_TG:
        --orangeTGoods;
        break;

    case AHB_YELLOW_TG:
        --yellowTGoods;
        break;

    case AHB_HEIRLOOM_TG:
        --heirloomTGoods;
        break;

    case AHB_GREY_I:
        --greyItems;
        break;

    case AHB_WHITE_I:
        --whiteItems;
        break;

    case AHB_GREEN_I:
        --greenItems;
        break;

    case AHB_BLUE_I:
        --blueItems;
        break;

    case AHB_PURPLE_I:
        --purpleItems;
        break;

    case AHB_ORANGE_I:
        --orangeItems;
        break;

    case AHB_YELLOW_I:
        --yellowItems;
        break;

    case AHB_HEIRLOOM_I:
        --heirloomItems;
        break;

    default:
        break;
    }
}

void AHBConfig::IncItemCounts(uint32 Class, uint32 Quality)
{
    IncItemCounts(AHBBinIndexForQuality(Class, Quality));
}

void AHBConfig::IncItemCounts(uint32 color)
{
    switch (color)
    {
    case AHB_GREY_TG:
        ++greyTGoods;
        break;

    case AHB_WHITE_TG:
        ++whiteTGoods;
        break;

    case AHB_GREEN_TG:
        ++greenTGoods;
        break;

    case AHB_BLUE_TG:
        ++blueTGoods;
        break;

    case AHB_PURPLE_TG:
        ++purpleTGoods;
        break;

    case AHB_ORANGE_TG:
        ++orangeTGoods;
        break;

    case AHB_YELLOW_TG:
        ++yellowTGoods;
        break;

    case AHB_HEIRLOOM_TG:
        ++heirloomTGoods;
        break;

    case AHB_GREY_I:
        ++greyItems;
        break;

    case AHB_WHITE_I:
        ++whiteItems;
        break;

    case AHB_GREEN_I:
        ++greenItems;
        break;

    case AHB_BLUE_I:
        ++blueItems;
        break;

    case AHB_PURPLE_I:
        ++purpleItems;
        break;

    case AHB_ORANGE_I:
        ++orangeItems;
        break;

    case AHB_YELLOW_I:
        ++yellowItems;
        break;

    case AHB_HEIRLOOM_I:
        ++heirloomItems;
        break;

    default:
        break;
    }
}

void AHBConfig::ResetItemCounts()
{
    greyTGoods   = 0;
    whiteTGoods  = 0;
    greenTGoods  = 0;
    blueTGoods   = 0;
    purpleTGoods = 0;
    orangeTGoods = 0;
    yellowTGoods = 0;
    heirloomTGoods = 0;

    greyItems    = 0;
    whiteItems   = 0;
    greenItems   = 0;
    blueItems    = 0;
    purpleItems  = 0;
    orangeItems  = 0;
    yellowItems  = 0;
    heirloomItems  = 0;
}

uint32 AHBConfig::TotalItemCounts()
{
    return(
        greyTGoods +
        whiteTGoods +
        greenTGoods +
        blueTGoods +
        purpleTGoods +
        orangeTGoods +
        yellowTGoods +
        heirloomTGoods +

        greyItems +
        whiteItems +
        greenItems +
        blueItems +
        purpleItems +
        orangeItems +
        yellowItems +
        heirloomItems);
}

uint32 AHBConfig::GetItemCounts(uint32 color)
{
    switch (color)
    {
        case AHB_GREY_TG:   return greyTGoods;
        case AHB_WHITE_TG:  return whiteTGoods;
        case AHB_GREEN_TG:  return greenTGoods;
        case AHB_BLUE_TG:   return blueTGoods;
        case AHB_PURPLE_TG: return purpleTGoods;
        case AHB_ORANGE_TG: return orangeTGoods;
        case AHB_YELLOW_TG: return yellowTGoods;
        case AHB_HEIRLOOM_TG: return heirloomTGoods;

        case AHB_GREY_I:    return greyItems;
        case AHB_WHITE_I:   return whiteItems;
        case AHB_GREEN_I:   return greenItems;
        case AHB_BLUE_I:    return blueItems;
        case AHB_PURPLE_I:  return purpleItems;
        case AHB_ORANGE_I:  return orangeItems;
        case AHB_YELLOW_I:  return yellowItems;
        case AHB_HEIRLOOM_I: return heirloomItems;

        default:            return 0;
    }
}


void AHBConfig::SetBidsPerInterval(uint32 value)
{
    buyerBidsPerInterval = value;
}

uint32 AHBConfig::GetBidsPerInterval()
{
    return buyerBidsPerInterval;
}

void AHBConfig::UpdateItemStats(uint32 id, uint32 stackSize, uint64 buyout)
{
    if (!stackSize)
    {
        return;
    }

    // 
    // Collects information about the item bought
    //

    uint32 perUnit = buyout / stackSize;

    if (itemsCount.count(id) == 0)
    {
        itemsCount[id] = 1;
        itemsSum[id]   = perUnit;
        itemsPrice[id] = perUnit;
    }
    else
    {
        itemsCount[id]++;

        //
        // Reset the statistics to force adapt to the market price.
        // Adds a little of randomness by adding/removing a range of 9 to the threshold.
        //

        if (itemsCount[id] > MarketResetThreshold + (urand(1, 19) - 10))
        {
            itemsCount[id] = 1;
            itemsSum[id]   = perUnit;
            itemsPrice[id] = perUnit;
        }
        else
        {
            //
            // Here is decided the price for single unit:
            // right now is a plain, boring average of the ~100 previous auctions.
            //

            itemsSum[id]   = (itemsSum[id] + perUnit);
            itemsPrice[id] = itemsSum[id] / itemsCount[id];
        }
    }

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Updating market price item={}, price={}", id, itemsPrice[id]);
    }
}

uint64 AHBConfig::GetItemPrice(uint32 id)
{
    if (itemsCount.count(id) != 0)
    {
        return itemsPrice[id];
    }

    return 0;
}

void AHBConfig::Initialize(std::set<uint32> botsIds)
{
    LOG_INFO("module", "Initializing configuration for AH {}...", AHID);

    InitializeFromFile();
    InitializeFromSql(botsIds);
    InitializeBins();
}

void AHBConfig::InitializeFromFile()
{
    //
    // Load from, the configuration file
    //

    DebugOut                       = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DEBUG"        , false);
    DebugOutConfig                 = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DEBUG_CONFIG" , false);
    DebugOutFilters                = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DEBUG_FILTERS", false);
    DebugOutBuyer                  = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DEBUG_BUYER"  , false);
    DebugOutSeller                 = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DEBUG_SELLER" , false);

    Timing                         = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.Timing"       , false);

    TraceSeller                    = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.TRACE_SELLER" , false);
    TraceBuyer                     = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.TRACE_BUYER"  , false);

    AHBSeller                      = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.EnableSeller"           , false);
    AHBBuyer                       = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.EnableBuyer"            , false);
    SellMethod                     = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.UseBuyPriceForSeller"   , false);
    BuyMethod                      = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.UseBuyPriceForBuyer"    , false);
    SellAtMarketPrice              = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.UseMarketPriceForSeller", false);
    MarketResetThreshold           = sConfigMgr->GetOption<uint32>("AuctionHouseBot.MarketResetThreshold"   , 25);
    DuplicatesCount                = sConfigMgr->GetOption<uint32>("AuctionHouseBot.DuplicatesCount"        , 0);
    DuplicatesTimeWindow           = sConfigMgr->GetOption<uint32>("AuctionHouseBot.DuplicatesTimeWindow"   , 1);
    DivisibleStacks                = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.DivisibleStacks"        , false);
    TradeGoodsFullStack            = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.TradeGoodsFullStack"    , false);
    TradeGoodsFullStackMaxQuality  = sConfigMgr->GetOption<uint32>("AuctionHouseBot.TradeGoodsFullStack.MaxQuality", 1);
    TradeGoodsFullStackMax         = sConfigMgr->GetOption<uint32>("AuctionHouseBot.TradeGoodsFullStack.Max", 0);
    TradeGoodsFullStackMaxUncommon = sConfigMgr->GetOption<uint32>("AuctionHouseBot.TradeGoodsFullStack.MaxUncommon", 0);
    ElapsingTimeClass              = sConfigMgr->GetOption<uint32>("AuctionHouseBot.ElapsingTimeClass"      , 1);
    ConsiderOnlyBotAuctions        = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.ConsiderOnlyBotAuctions", false);
    SellZeroPriceItems             = sConfigMgr->GetOption<bool>  ("AuctionHouseBot.SellZeroPriceItems"     , false);
    ItemsPerCycle                  = sConfigMgr->GetOption<uint32>("AuctionHouseBot.ItemsPerCycle"          , 200);

    //
    // Attainable item sources: all item types are included (attainable sources are
    // loaded from SQL in InitializeFromSql)
    //

    //
    //
    // Whitelists
    //

    SellerWhiteList                = getCommaSeparatedIntegers(sConfigMgr->GetOption<std::string>("AuctionHouseBot.SellerWhiteList", ""));

    //
    // Per-item final price multiplier: itemID:percent pairs, 100 = unchanged.
    //

    PriceMultiplierPercentByItemID.clear();
    parseItemValueMap(PriceMultiplierPercentByItemID,
        sConfigMgr->GetOption<std::string>("AuctionHouseBot.PriceMultiplier.ItemPercent", ""));
}

void AHBConfig::InitializeFromSql(std::set<uint32> botsIds)
{
    //
    // Load min and max items
    //

    SetMinItems(WorldDatabase.Query("SELECT minitems FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxItems(WorldDatabase.Query("SELECT maxitems FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    //
    // Load percentages
    //

    uint32 greytg   = WorldDatabase.Query("SELECT percentgreytradegoods   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 whitetg  = WorldDatabase.Query("SELECT percentwhitetradegoods  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 greentg  = WorldDatabase.Query("SELECT percentgreentradegoods  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 bluetg   = WorldDatabase.Query("SELECT percentbluetradegoods   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 purpletg = WorldDatabase.Query("SELECT percentpurpletradegoods FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 orangetg = WorldDatabase.Query("SELECT percentorangetradegoods FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 yellowtg = WorldDatabase.Query("SELECT percentyellowtradegoods FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();

    uint32 greyi    = WorldDatabase.Query("SELECT percentgreyitems        FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 whitei   = WorldDatabase.Query("SELECT percentwhiteitems       FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 greeni   = WorldDatabase.Query("SELECT percentgreenitems       FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 bluei    = WorldDatabase.Query("SELECT percentblueitems        FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 purplei  = WorldDatabase.Query("SELECT percentpurpleitems      FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 orangei  = WorldDatabase.Query("SELECT percentorangeitems      FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();
    uint32 yellowi  = WorldDatabase.Query("SELECT percentyellowitems      FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>();

    SetPercentages(greytg, whitetg, greentg, bluetg, purpletg, orangetg, yellowtg, greyi, whitei, greeni, bluei, purplei, orangei, yellowi);

    // 
    // Load min and max prices
    // 

    SetMinPrice(AHB_GREY  , WorldDatabase.Query("SELECT minpricegrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_GREY  , WorldDatabase.Query("SELECT maxpricegrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_WHITE , WorldDatabase.Query("SELECT minpricewhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_WHITE , WorldDatabase.Query("SELECT maxpricewhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_GREEN , WorldDatabase.Query("SELECT minpricegreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_GREEN , WorldDatabase.Query("SELECT maxpricegreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_BLUE  , WorldDatabase.Query("SELECT minpriceblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_BLUE  , WorldDatabase.Query("SELECT maxpriceblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_PURPLE, WorldDatabase.Query("SELECT minpricepurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_PURPLE, WorldDatabase.Query("SELECT maxpricepurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_ORANGE, WorldDatabase.Query("SELECT minpriceorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_ORANGE, WorldDatabase.Query("SELECT maxpriceorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinPrice(AHB_YELLOW, WorldDatabase.Query("SELECT minpriceyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxPrice(AHB_YELLOW, WorldDatabase.Query("SELECT maxpriceyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    // 
    // Load min and max bid prices
    // 

    SetMinBidPrice(AHB_GREY  , WorldDatabase.Query("SELECT minbidpricegrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_GREY  , WorldDatabase.Query("SELECT maxbidpricegrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_WHITE , WorldDatabase.Query("SELECT minbidpricewhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_WHITE , WorldDatabase.Query("SELECT maxbidpricewhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_GREEN , WorldDatabase.Query("SELECT minbidpricegreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_GREEN , WorldDatabase.Query("SELECT maxbidpricegreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_BLUE  , WorldDatabase.Query("SELECT minbidpriceblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_BLUE  , WorldDatabase.Query("SELECT maxbidpriceblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_PURPLE, WorldDatabase.Query("SELECT minbidpricepurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_PURPLE, WorldDatabase.Query("SELECT maxbidpricepurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_ORANGE, WorldDatabase.Query("SELECT minbidpriceorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_ORANGE, WorldDatabase.Query("SELECT maxbidpriceorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMinBidPrice(AHB_YELLOW, WorldDatabase.Query("SELECT minbidpriceyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxBidPrice(AHB_YELLOW, WorldDatabase.Query("SELECT maxbidpriceyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    // 
    // Load max stacks
    // 

    SetMaxStack(AHB_GREY  , WorldDatabase.Query("SELECT maxstackgrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_WHITE , WorldDatabase.Query("SELECT maxstackwhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_GREEN , WorldDatabase.Query("SELECT maxstackgreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_BLUE  , WorldDatabase.Query("SELECT maxstackblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_PURPLE, WorldDatabase.Query("SELECT maxstackpurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_ORANGE, WorldDatabase.Query("SELECT maxstackorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetMaxStack(AHB_YELLOW, WorldDatabase.Query("SELECT maxstackyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Settings for Auctionhouse {}", GetAHID());

        LOG_INFO("module", "minItems                = {}", GetMinItems());
        LOG_INFO("module", "maxItems                = {}", GetMaxItems());

        LOG_INFO("module", "percentGreyTradeGoods   = {}", GetPercentages(AHB_GREY_TG));
        LOG_INFO("module", "percentWhiteTradeGoods  = {}", GetPercentages(AHB_WHITE_TG));
        LOG_INFO("module", "percentGreenTradeGoods  = {}", GetPercentages(AHB_GREEN_TG));
        LOG_INFO("module", "percentBlueTradeGoods   = {}", GetPercentages(AHB_BLUE_TG));
        LOG_INFO("module", "percentPurpleTradeGoods = {}", GetPercentages(AHB_PURPLE_TG));
        LOG_INFO("module", "percentOrangeTradeGoods = {}", GetPercentages(AHB_ORANGE_TG));
        LOG_INFO("module", "percentYellowTradeGoods = {}", GetPercentages(AHB_YELLOW_TG));
        LOG_INFO("module", "percentGreyItems        = {}", GetPercentages(AHB_GREY_I));
        LOG_INFO("module", "percentWhiteItems       = {}", GetPercentages(AHB_WHITE_I));
        LOG_INFO("module", "percentGreenItems       = {}", GetPercentages(AHB_GREEN_I));
        LOG_INFO("module", "percentBlueItems        = {}", GetPercentages(AHB_BLUE_I));
        LOG_INFO("module", "percentPurpleItems      = {}", GetPercentages(AHB_PURPLE_I));
        LOG_INFO("module", "percentOrangeItems      = {}", GetPercentages(AHB_ORANGE_I));
        LOG_INFO("module", "percentYellowItems      = {}", GetPercentages(AHB_YELLOW_I));

        LOG_INFO("module", "minPriceGrey            = {}", GetMinPrice(AHB_GREY));
        LOG_INFO("module", "maxPriceGrey            = {}", GetMaxPrice(AHB_GREY));
        LOG_INFO("module", "minPriceWhite           = {}", GetMinPrice(AHB_WHITE));
        LOG_INFO("module", "maxPriceWhite           = {}", GetMaxPrice(AHB_WHITE));
        LOG_INFO("module", "minPriceGreen           = {}", GetMinPrice(AHB_GREEN));
        LOG_INFO("module", "maxPriceGreen           = {}", GetMaxPrice(AHB_GREEN));
        LOG_INFO("module", "minPriceBlue            = {}", GetMinPrice(AHB_BLUE));
        LOG_INFO("module", "maxPriceBlue            = {}", GetMaxPrice(AHB_BLUE));
        LOG_INFO("module", "minPricePurple          = {}", GetMinPrice(AHB_PURPLE));
        LOG_INFO("module", "maxPricePurple          = {}", GetMaxPrice(AHB_PURPLE));
        LOG_INFO("module", "minPriceOrange          = {}", GetMinPrice(AHB_ORANGE));
        LOG_INFO("module", "maxPriceOrange          = {}", GetMaxPrice(AHB_ORANGE));
        LOG_INFO("module", "minPriceYellow          = {}", GetMinPrice(AHB_YELLOW));
        LOG_INFO("module", "maxPriceYellow          = {}", GetMaxPrice(AHB_YELLOW));

        LOG_INFO("module", "minBidPriceGrey         = {}", GetMinBidPrice(AHB_GREY));
        LOG_INFO("module", "maxBidPriceGrey         = {}", GetMaxBidPrice(AHB_GREY));
        LOG_INFO("module", "minBidPriceWhite        = {}", GetMinBidPrice(AHB_WHITE));
        LOG_INFO("module", "maxBidPriceWhite        = {}", GetMaxBidPrice(AHB_WHITE));
        LOG_INFO("module", "minBidPriceGreen        = {}", GetMinBidPrice(AHB_GREEN));
        LOG_INFO("module", "maxBidPriceGreen        = {}", GetMaxBidPrice(AHB_GREEN));
        LOG_INFO("module", "minBidPriceBlue         = {}", GetMinBidPrice(AHB_BLUE));
        LOG_INFO("module", "maxBidPriceBlue         = {}", GetMinBidPrice(AHB_BLUE));
        LOG_INFO("module", "minBidPricePurple       = {}", GetMinBidPrice(AHB_PURPLE));
        LOG_INFO("module", "maxBidPricePurple       = {}", GetMaxBidPrice(AHB_PURPLE));
        LOG_INFO("module", "minBidPriceOrange       = {}", GetMinBidPrice(AHB_ORANGE));
        LOG_INFO("module", "maxBidPriceOrange       = {}", GetMaxBidPrice(AHB_ORANGE));
        LOG_INFO("module", "minBidPriceYellow       = {}", GetMinBidPrice(AHB_YELLOW));
        LOG_INFO("module", "maxBidPriceYellow       = {}", GetMaxBidPrice(AHB_YELLOW));

        LOG_INFO("module", "maxStackGrey            = {}", GetMaxStack(AHB_GREY));
        LOG_INFO("module", "maxStackWhite           = {}", GetMaxStack(AHB_WHITE));
        LOG_INFO("module", "maxStackGreen           = {}", GetMaxStack(AHB_GREEN));
        LOG_INFO("module", "maxStackBlue            = {}", GetMaxStack(AHB_BLUE));
        LOG_INFO("module", "maxStackPurple          = {}", GetMaxStack(AHB_PURPLE));
        LOG_INFO("module", "maxStackOrange          = {}", GetMaxStack(AHB_ORANGE));
        LOG_INFO("module", "maxStackYellow          = {}", GetMaxStack(AHB_YELLOW));
    }

    //
    // Reset the situation of the auction house
    //

    ResetItemCounts();

    //
    // Update the situation of the auction house
    //

    AuctionHouseObject* auctionHouse = sAuctionMgr->GetAuctionsMap(GetAHFID());
    uint32              auctions     = auctionHouse->Getcount();

    if (auctions)
    {
        for (AuctionHouseObject::AuctionEntryMap::const_iterator itr = auctionHouse->GetAuctionsBegin(); itr != auctionHouse->GetAuctionsEnd(); ++itr)
        {
            AuctionEntry* Aentry = itr->second;
            Item*         item   = sAuctionMgr->GetAItem(Aentry->item_guid);

            //
            // If it has to only consider the bots auctions, skip the ones belonging to the players
            //

            if (ConsiderOnlyBotAuctions)
            {
                if (botsIds.find(Aentry->owner.GetCounter()) == botsIds.end())
                {
                    continue;
                }
            }

            if (item)
            {
                ItemTemplate const* prototype = item->GetTemplate();

                if (prototype)
                {
                    switch (prototype->Quality)
                    {
                    case AHB_GREY:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_GREY_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_GREY_I);
                        }
                        break;

                    case AHB_WHITE:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_WHITE_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_WHITE_I);
                        }

                        break;

                    case AHB_GREEN:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_GREEN_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_GREEN_I);
                        }

                        break;

                    case AHB_BLUE:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_BLUE_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_BLUE_I);
                        }

                        break;

                    case AHB_PURPLE:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_PURPLE_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_PURPLE_I);
                        }

                        break;

                    case AHB_ORANGE:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_ORANGE_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_ORANGE_I);
                        }

                        break;

                    case AHB_YELLOW:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_YELLOW_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_YELLOW_I);
                        }

                        break;

                    case AHB_HEIRLOOM:
                        if (prototype->Class == ITEM_CLASS_TRADE_GOODS)
                        {
                            IncItemCounts(AHB_HEIRLOOM_TG);
                        }
                        else
                        {
                            IncItemCounts(AHB_HEIRLOOM_I);
                        }

                        break;
                    }
                }
            }
        }
    }

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Current situation for the auctionhouse {}", GetAHID());
        LOG_INFO("module", "    Grey   Trade Goods {}", GetItemCounts(AHB_GREY_TG));
        LOG_INFO("module", "    White  Trade Goods {}", GetItemCounts(AHB_WHITE_TG));
        LOG_INFO("module", "    Green  Trade Goods {}", GetItemCounts(AHB_GREEN_TG));
        LOG_INFO("module", "    Blue   Trade Goods {}", GetItemCounts(AHB_BLUE_TG));
        LOG_INFO("module", "    Purple Trade Goods {}", GetItemCounts(AHB_PURPLE_TG));
        LOG_INFO("module", "    Orange Trade Goods {}", GetItemCounts(AHB_ORANGE_TG));
        LOG_INFO("module", "    Yellow Trade Goods {}", GetItemCounts(AHB_YELLOW_TG));
        LOG_INFO("module", "    Heirloom Trade Goods {}", GetItemCounts(AHB_HEIRLOOM_TG));
        LOG_INFO("module", "    Grey   Items       {}", GetItemCounts(AHB_GREY_I));
        LOG_INFO("module", "    White  Items       {}", GetItemCounts(AHB_WHITE_I));
        LOG_INFO("module", "    Green  Items       {}", GetItemCounts(AHB_GREEN_I));
        LOG_INFO("module", "    Blue   Items       {}", GetItemCounts(AHB_BLUE_I));
        LOG_INFO("module", "    Purple Items       {}", GetItemCounts(AHB_PURPLE_I));
        LOG_INFO("module", "    Orange Items       {}", GetItemCounts(AHB_ORANGE_I));
        LOG_INFO("module", "    Yellow Items       {}", GetItemCounts(AHB_YELLOW_I));
        LOG_INFO("module", "    Heirloom Items     {}", GetItemCounts(AHB_HEIRLOOM_I));
    }

    //
    // Auctions buyer
    //

    SetBuyerPrice(AHB_GREY  , WorldDatabase.Query("SELECT buyerpricegrey   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_WHITE , WorldDatabase.Query("SELECT buyerpricewhite  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_GREEN , WorldDatabase.Query("SELECT buyerpricegreen  FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_BLUE  , WorldDatabase.Query("SELECT buyerpriceblue   FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_PURPLE, WorldDatabase.Query("SELECT buyerpricepurple FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_ORANGE, WorldDatabase.Query("SELECT buyerpriceorange FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());
    SetBuyerPrice(AHB_YELLOW, WorldDatabase.Query("SELECT buyerpriceyellow FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    //
    // Load bidding interval
    //

    SetBiddingInterval(WorldDatabase.Query("SELECT buyerbiddinginterval FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    //
    // Load bids per interval
    //

    SetBidsPerInterval(WorldDatabase.Query("SELECT buyerbidsperinterval FROM mod_auctionhousebot WHERE auctionhouse = {}", GetAHID())->Fetch()->Get<uint32>());

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Current Settings for Auctionhouse {} buyer", GetAHID());
        LOG_INFO("module", "buyerPriceGrey          = {}", GetBuyerPrice(AHB_GREY));
        LOG_INFO("module", "buyerPriceWhite         = {}", GetBuyerPrice(AHB_WHITE));
        LOG_INFO("module", "buyerPriceGreen         = {}", GetBuyerPrice(AHB_GREEN));
        LOG_INFO("module", "buyerPriceBlue          = {}", GetBuyerPrice(AHB_BLUE));
        LOG_INFO("module", "buyerPricePurple        = {}", GetBuyerPrice(AHB_PURPLE));
        LOG_INFO("module", "buyerPriceOrange        = {}", GetBuyerPrice(AHB_ORANGE));
        LOG_INFO("module", "buyerPriceYellow        = {}", GetBuyerPrice(AHB_YELLOW));
        LOG_INFO("module", "buyerBiddingInterval    = {}", GetBiddingInterval());
        LOG_INFO("module", "buyerBidsPerInterval    = {}", GetBidsPerInterval());
    }

    // 
    // Reload the list of npc items
    // 

    NpcItems.clear();

    QueryResult npcResults = WorldDatabase.Query("SELECT distinct item FROM npc_vendor");

    if (npcResults)
    {
        do
        {
            Field* fields = npcResults->Fetch();
            NpcItems.insert(fields[0].Get<int32>());

        } while (npcResults->NextRow());
    }
    else
    {
        if (DebugOutConfig)
        {
            LOG_ERROR("module", "AuctionHouseBot: failed to retrieve npc items");
        }
    }

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Loaded {} items from NPCs", uint32(NpcItems.size()));
    }

    // 
    // Reload the list from the lootable items
    // 

    LootItems.clear();

    // Rows with reference != 0 fire the referenced loot template instead of the
    // row's own item (LootTemplate::Process -> Referenced->Process), so they never
    // materialize their own item. Only count rows that drop their own item.
    QueryResult itemsResults = WorldDatabase.Query(
        "SELECT item FROM creature_loot_template      WHERE reference = 0 UNION "
        "SELECT item FROM reference_loot_template     WHERE reference = 0 UNION "
        "SELECT item FROM disenchant_loot_template    WHERE reference = 0 UNION "
        "SELECT item FROM fishing_loot_template       WHERE reference = 0 UNION "
        "SELECT item FROM gameobject_loot_template    WHERE reference = 0 UNION "
        "SELECT item FROM item_loot_template          WHERE reference = 0 UNION "
        "SELECT item FROM milling_loot_template       WHERE reference = 0 UNION "
        "SELECT item FROM pickpocketing_loot_template WHERE reference = 0 UNION "
        "SELECT item FROM prospecting_loot_template   WHERE reference = 0 UNION "
        "SELECT item FROM skinning_loot_template       WHERE reference = 0 UNION "
        "SELECT item FROM player_loot_template         WHERE reference = 0 UNION "
        "SELECT item FROM mail_loot_template           WHERE reference = 0 UNION "
        "SELECT item FROM spell_loot_template          WHERE reference = 0");

    if (itemsResults)
    {
        do
        {
            Field* fields = itemsResults->Fetch();
            LootItems.insert(fields[0].Get<uint32>());

        } while (itemsResults->NextRow());
    }
    else
    {
        if (DebugOutConfig)
        {
            LOG_ERROR("module", "AuctionHouseBot: failed to retrieve loot items");
        }
    }

    //
    // Include profession items (3,660 rows from the profession-visuals DB)
    //

    itemsResults = WorldDatabase.Query(
        "SELECT item FROM auctionhousebot_professionItems");

    if (itemsResults)
    {
        do
        {
            Field* fields = itemsResults->Fetch();
            ProfessionItems.insert(fields[0].Get<uint32>());
        } while (itemsResults->NextRow());
    }

    //
    // Include quest reward items (RewardItem1-4, RewardChoiceItemID1-6, ItemDrop1-4)
    //

    itemsResults = WorldDatabase.Query(
        "SELECT DISTINCT RewardItem1 FROM quest_template WHERE RewardItem1 > 0 "
        "UNION SELECT DISTINCT RewardItem2 FROM quest_template WHERE RewardItem2 > 0 "
        "UNION SELECT DISTINCT RewardItem3 FROM quest_template WHERE RewardItem3 > 0 "
        "UNION SELECT DISTINCT RewardItem4 FROM quest_template WHERE RewardItem4 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID1 FROM quest_template WHERE RewardChoiceItemID1 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID2 FROM quest_template WHERE RewardChoiceItemID2 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID3 FROM quest_template WHERE RewardChoiceItemID3 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID4 FROM quest_template WHERE RewardChoiceItemID4 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID5 FROM quest_template WHERE RewardChoiceItemID5 > 0 "
        "UNION SELECT DISTINCT RewardChoiceItemID6 FROM quest_template WHERE RewardChoiceItemID6 > 0 "
        "UNION SELECT DISTINCT ItemDrop1 FROM quest_template WHERE ItemDrop1 > 0 "
        "UNION SELECT DISTINCT ItemDrop2 FROM quest_template WHERE ItemDrop2 > 0 "
        "UNION SELECT DISTINCT ItemDrop3 FROM quest_template WHERE ItemDrop3 > 0 "
        "UNION SELECT DISTINCT ItemDrop4 FROM quest_template WHERE ItemDrop4 > 0");

    if (itemsResults)
    {
        do
        {
            Field* fields = itemsResults->Fetch();
            QuestItemItems.insert(fields[0].Get<uint32>());
        } while (itemsResults->NextRow());
    }

    //
    // Include achievement reward items
    //

    itemsResults = WorldDatabase.Query(
        "SELECT DISTINCT ItemID FROM achievement_reward WHERE ItemID > 0");

    if (itemsResults)
    {
        do
        {
            Field* fields = itemsResults->Fetch();
            AchievementItems.insert(fields[0].Get<uint32>());
        } while (itemsResults->NextRow());
    }

    if (DebugOutConfig)
    {
        LOG_INFO("module", "Loaded {} items from lootable items", uint32(LootItems.size()));
        LOG_INFO("module", "Loaded {} items from profession items", uint32(ProfessionItems.size()));
        LOG_INFO("module", "Loaded {} items from quest rewards", uint32(QuestItemItems.size()));
        LOG_INFO("module", "Loaded {} items from achievement rewards", uint32(AchievementItems.size()));
    }
}

void AHBConfig::InitializeBins()
{
    //
    // Build the seller item list from attainable sources (loot tables, vendor items,
    // profession items, quest rewards and achievement rewards), gated by the AH-posting
    // blocking rules (Soulbind/quest-bound, conjured, duration/holiday, zone/instance-bound
    // and lootable). The SellerWhiteList, when provided, replaces the attainable-source gate.
    //

    ItemTemplateContainer const* its = sObjectMgr->GetItemTemplateStore();

    //
    // Clear the previous bins and sets
    //

    GreyTradeGoodsBin.clear();
    WhiteTradeGoodsBin.clear();
    GreenTradeGoodsBin.clear();
    BlueTradeGoodsBin.clear();
    PurpleTradeGoodsBin.clear();
    OrangeTradeGoodsBin.clear();
    YellowTradeGoodsBin.clear();
    HeirloomTradeGoodsBin.clear();

    GreyItemsBin.clear();
    WhiteItemsBin.clear();
    GreenItemsBin.clear();
    BlueItemsBin.clear();
    PurpleItemsBin.clear();
    OrangeItemsBin.clear();
    YellowItemsBin.clear();
    HeirloomItemsBin.clear();

    GreyTradeGoodsSet.clear();
    WhiteTradeGoodsSet.clear();
    GreenTradeGoodsSet.clear();
    BlueTradeGoodsSet.clear();
    PurpleTradeGoodsSet.clear();
    OrangeTradeGoodsSet.clear();
    YellowTradeGoodsSet.clear();
    HeirloomTradeGoodsSet.clear();

    GreyItemsSet.clear();
    WhiteItemsSet.clear();
    GreenItemsSet.clear();
    BlueItemsSet.clear();
    PurpleItemsSet.clear();
    OrangeItemsSet.clear();
    YellowItemsSet.clear();
    HeirloomItemsSet.clear();

    const bool whitelisting = !SellerWhiteList.empty();

    for (ItemTemplateContainer::const_iterator itr = its->begin(); itr != its->end(); ++itr)
    {
        //
        // Attainable source gate (or explicit whitelist)
        //

        if (whitelisting)
        {
            if (SellerWhiteList.find(itr->second.ItemId) == SellerWhiteList.end())
            {
                continue;
            }
        }
        else
        {
            bool isAttainable = false;

            if (NpcItems.find(itr->second.ItemId) != NpcItems.end() ||
                LootItems.find(itr->second.ItemId) != LootItems.end() ||
                ProfessionItems.find(itr->second.ItemId) != ProfessionItems.end() ||
                QuestItemItems.find(itr->second.ItemId) != QuestItemItems.end() ||
                AchievementItems.find(itr->second.ItemId) != AchievementItems.end())
            {
                isAttainable = true;
            }

            if (!isAttainable)
            {
                continue;
            }
        }

        //
        // Exclude soulbound items (client/server cannot auction them)
        //

        if (itr->second.Bonding == BIND_WHEN_PICKED_UP || itr->second.Bonding == BIND_QUEST_ITEM)
        {
            if (DebugOutFilters)
            {
                LOG_INFO("module", "AuctionHouseBot: Item {} disabled (soulbound item)", itr->second.ItemId);
            }
            continue;
        }

        //
        // Exclude conjured items
        //

        if (itr->second.Flags & ITEM_FLAG_CONJURED)
        {
            if (DebugOutFilters)
            {
                LOG_INFO("module", "AuctionHouseBot: Item {} disabled (conjured item)", itr->second.ItemId);
            }
            continue;
        }

        //
        // Exclude items with a duration or holiday binding
        //

        if (itr->second.Duration > 0 || itr->second.HolidayId > 0)
        {
            if (DebugOutFilters)
            {
                LOG_INFO("module", "AuctionHouseBot: Item {} disabled (duration or holiday bound)", itr->second.ItemId);
            }
            continue;
        }

        //
        // Exclude items bound to a zone or instance
        //

        if (itr->second.Area > 0 || itr->second.Map > 0)
        {
            if (DebugOutFilters)
            {
                LOG_INFO("module", "AuctionHouseBot: Item {} disabled (zone or instance bound)", itr->second.ItemId);
            }
            continue;
        }

        //
        // Exclude lootable items (bags and other loot templates)
        //

        if (itr->second.Flags & ITEM_FLAG_HAS_LOOT)
        {
            if (DebugOutFilters)
            {
                LOG_INFO("module", "AuctionHouseBot: Item {} disabled (lootable item)", itr->second.ItemId);
            }
            continue;
        }

        //
        // Now that the item passed all the tests, organize it by quality
        //

        if (itr->second.Class == ITEM_CLASS_TRADE_GOODS)
        {
            switch (itr->second.Quality)
            {
            case AHB_GREY:
                if (GreyTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    GreyTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_WHITE:
                if (WhiteTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    WhiteTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_GREEN:
                if (GreenTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    GreenTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_BLUE:
                if (BlueTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    BlueTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_PURPLE:
                if (PurpleTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    PurpleTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_ORANGE:
                if (OrangeTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    OrangeTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_YELLOW:
                if (YellowTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    YellowTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_HEIRLOOM:
                if (HeirloomTradeGoodsSet.insert(itr->second.ItemId).second)
                {
                    HeirloomTradeGoodsBin.push_back(itr->second.ItemId);
                }
                break;
            }
        }
        else
        {
            switch (itr->second.Quality)
            {
            case AHB_GREY:
                if (GreyItemsSet.insert(itr->second.ItemId).second)
                {
                    GreyItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_WHITE:
                if (WhiteItemsSet.insert(itr->second.ItemId).second)
                {
                    WhiteItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_GREEN:
                if (GreenItemsSet.insert(itr->second.ItemId).second)
                {
                    GreenItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_BLUE:
                if (BlueItemsSet.insert(itr->second.ItemId).second)
                {
                    BlueItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_PURPLE:
                if (PurpleItemsSet.insert(itr->second.ItemId).second)
                {
                    PurpleItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_ORANGE:
                if (OrangeItemsSet.insert(itr->second.ItemId).second)
                {
                    OrangeItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_YELLOW:
                if (YellowItemsSet.insert(itr->second.ItemId).second)
                {
                    YellowItemsBin.push_back(itr->second.ItemId);
                }
                break;

            case AHB_HEIRLOOM:
                if (HeirloomItemsSet.insert(itr->second.ItemId).second)
                {
                    HeirloomItemsBin.push_back(itr->second.ItemId);
                }
                break;
            }
        }
    }

    //
    // Perform reporting and the last check: if no items are enabled, clear the bins
    //

    uint32 totalTradeGoods = static_cast<uint32>(GreyTradeGoodsBin.size()) +
                             static_cast<uint32>(WhiteTradeGoodsBin.size()) +
                             static_cast<uint32>(GreenTradeGoodsBin.size()) +
                             static_cast<uint32>(BlueTradeGoodsBin.size()) +
                             static_cast<uint32>(PurpleTradeGoodsBin.size()) +
                             static_cast<uint32>(OrangeTradeGoodsBin.size()) +
                             static_cast<uint32>(YellowTradeGoodsBin.size()) +
                             static_cast<uint32>(HeirloomTradeGoodsBin.size());

    uint32 totalItems = static_cast<uint32>(GreyItemsBin.size()) +
                        static_cast<uint32>(WhiteItemsBin.size()) +
                        static_cast<uint32>(GreenItemsBin.size()) +
                        static_cast<uint32>(BlueItemsBin.size()) +
                        static_cast<uint32>(PurpleItemsBin.size()) +
                        static_cast<uint32>(OrangeItemsBin.size()) +
                        static_cast<uint32>(YellowItemsBin.size()) +
                        static_cast<uint32>(HeirloomItemsBin.size());

    uint32 grandTotal = totalTradeGoods + totalItems;

    LOG_INFO("module", "AHBot: Configuration for ah {}", AHID);

    if (whitelisting)
    {
        LOG_INFO("module", ">> Using a whitelist of {} items", uint32(SellerWhiteList.size()));
    }
    else
    {
        LOG_INFO("module", ">> No whitelist detected, using {} attainable items (loot, NPC, profession, quest and achievement sources)", grandTotal);
    }

    if (grandTotal == 0)
    {
        LOG_ERROR("module", "AHBot: No enabled items! Selling will be disabled!");

        GreyTradeGoodsBin.clear();
        WhiteTradeGoodsBin.clear();
        GreenTradeGoodsBin.clear();
        BlueTradeGoodsBin.clear();
        PurpleTradeGoodsBin.clear();
        OrangeTradeGoodsBin.clear();
        YellowTradeGoodsBin.clear();
        HeirloomTradeGoodsBin.clear();
        GreyItemsBin.clear();
        WhiteItemsBin.clear();
        GreenItemsBin.clear();
        BlueItemsBin.clear();
        PurpleItemsBin.clear();
        OrangeItemsBin.clear();
        YellowItemsBin.clear();
        HeirloomItemsBin.clear();

        GreyTradeGoodsSet.clear();
        WhiteTradeGoodsSet.clear();
        GreenTradeGoodsSet.clear();
        BlueTradeGoodsSet.clear();
        PurpleTradeGoodsSet.clear();
        OrangeTradeGoodsSet.clear();
        YellowTradeGoodsSet.clear();
        HeirloomTradeGoodsSet.clear();
        GreyItemsSet.clear();
        WhiteItemsSet.clear();
        GreenItemsSet.clear();
        BlueItemsSet.clear();
        PurpleItemsSet.clear();
        OrangeItemsSet.clear();
        YellowItemsSet.clear();
        HeirloomItemsSet.clear();

        AHBSeller = false;

        return;
    }

    LOG_INFO("module", ">>");
    LOG_INFO("module", ">> Enabled items breakdown:");
    // Header: Right-aligned within 6-character fields
    LOG_INFO("module", ">>\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}",
        "grey", "white", "green", "blue", "purple", "orange", "yellow", "heirloom");

    // Trade Goods Counts: Right-aligned within 6-character fields
    LOG_INFO("module", ">>\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\ttrade goods",
        static_cast<uint32>(GreyTradeGoodsBin.size()),
        static_cast<uint32>(WhiteTradeGoodsBin.size()),
        static_cast<uint32>(GreenTradeGoodsBin.size()),
        static_cast<uint32>(BlueTradeGoodsBin.size()),
        static_cast<uint32>(PurpleTradeGoodsBin.size()),
        static_cast<uint32>(OrangeTradeGoodsBin.size()),
        static_cast<uint32>(YellowTradeGoodsBin.size()),
        static_cast<uint32>(HeirloomTradeGoodsBin.size()));

    // Items Counts: Right-aligned within 6-character fields
    LOG_INFO("module", ">>\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\t{:>6}\titems",
        static_cast<uint32>(GreyItemsBin.size()),
        static_cast<uint32>(WhiteItemsBin.size()),
        static_cast<uint32>(GreenItemsBin.size()),
        static_cast<uint32>(BlueItemsBin.size()),
        static_cast<uint32>(PurpleItemsBin.size()),
        static_cast<uint32>(OrangeItemsBin.size()),
        static_cast<uint32>(YellowItemsBin.size()),
        static_cast<uint32>(HeirloomItemsBin.size()));

    // Final Log Info for Total Counts
    LOG_INFO("module", ">>");
    LOG_INFO("module", ">> Using {} enabled items ({} trade goods and {} other items)", grandTotal, totalTradeGoods, totalItems);
}

std::set<uint32> AHBConfig::getCommaSeparatedIntegers(std::string text)
{
    std::string       value;
    std::stringstream stream;
    std::set<uint32>  ret;

    stream.str(text);

    //
    // Continue to precess comma separated values
    //

    while (std::getline(stream, value, ','))
    {
        ret.insert(atoi(value.c_str()));
    }

    return ret;
}

void AHBConfig::parseItemValueMap(std::unordered_map<uint32, uint32>& out, std::string const& text)
{
    std::string       value;
    std::stringstream stream(text);

    while (std::getline(stream, value, ','))
    {
        //
        // Trim surrounding whitespace so "1:50, 2:75" works.
        //

        auto const first = std::find_if(value.begin(), value.end(), [](unsigned char c) { return !std::isspace(c); });
        auto const last  = std::find_if(value.rbegin(), value.rend(), [](unsigned char c) { return !std::isspace(c); }).base();
        if (first >= last)
            continue;

        value = std::string(first, last);

        std::size_t const colon = value.find(':');
        if (colon == std::string::npos || colon == 0 || colon + 1 >= value.size())
        {
            LOG_DEBUG("module", "AHBot: ignoring invalid item value pair '{}'", value);
            continue;
        }

        char* idEnd    = nullptr;
        char* valueEnd = nullptr;
        unsigned long const id     = std::strtoul(value.c_str(), &idEnd, 10);
        unsigned long const amount = std::strtoul(value.c_str() + colon + 1, &valueEnd, 10);

        if (idEnd != value.c_str() + colon || valueEnd != value.c_str() + value.size() ||
            id == 0 || id > std::numeric_limits<uint32>::max() ||
            amount == 0 || amount > std::numeric_limits<uint32>::max())
        {
            LOG_DEBUG("module", "AHBot: ignoring invalid item value pair '{}'", value);
            continue;
        }

        out[uint32(id)] = uint32(amount);
    }
}
