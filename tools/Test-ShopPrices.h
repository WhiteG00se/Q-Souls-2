#pragma once

static int testShopPrices(void)
{
    // Dagger, discounted item, free boss trade, three lifegems, most expensive rate.
    static const unsigned items[] = {1000000, 11010000, 5400000, 60010000, 60020000, 60030000, 2000000};
    static const float rates[] = {1, 0.8f, 0, 1, 1, 1, 8}, reduced[] = {0.1f, 0.08f, 0, 1, 1, 1, 0.8f};
    enum { rows = ARRAYSIZE(items), start = 64+24*rows };
    BYTE file[start + ShopRow*rows] = {0}, before[sizeof(file)];
    file[10] = rows;
    file[0x2d] = 4;
    strcpy((char *)file+12, "SHOP_LINEUP_PARAM");
    for (int i=0; i<rows; ++i) {
        *(DWORD *)(file+64+24*i) = 100+i;
        *(DWORD *)(file+72+24*i) = start + ShopRow*i;
        BYTE *row = file + start + ShopRow*i;
        memset(row, 7, ShopRow);
        memcpy(row, &items[i], 4);
        memcpy(row+ShopPriceRate, &rates[i], 4);
    }
    memcpy(before, file, sizeof(file));
    CHECK(!applyShopPrices(file, sizeof(file)-1) && !memcmp(file, before, sizeof(file)));
    for (int pass=0; pass<2; ++pass) { // Loading the same table again changes nothing.
        CHECK(applyShopPrices(file, sizeof(file)));
        for (int i=0; i<rows; ++i) {
            float rate = paramFloat(file+start+ShopRow*i, ShopPriceRate);
            CHECK(rate > reduced[i]-0.0001f && rate < reduced[i]+0.0001f);
            memcpy(before+start+ShopRow*i+ShopPriceRate, &rate, 4);
        }
        CHECK(!memcmp(file, before, sizeof(file)));
    }
    return 0;
}

static int testSellPrices(void)
{
    // Lacerating Knife, Reinforced Club, undiscounted item.
    static const int items[][4] = {{60600000,350,35,28}, {2430000,2000,200,160}, {1000000,2000,200,200}};
    enum { rows = ARRAYSIZE(items), start = 64+24*rows };
    BYTE file[start + ItemRow*rows] = {0}, expected[sizeof(file)];
    file[10] = rows;
    file[0x2d] = 4;
    strcpy((char *)file+12, "ITEM_PARAM");
    for (int i=0; i<rows; ++i) {
        *(DWORD *)(file+64+24*i) = items[i][0];
        *(DWORD *)(file+72+24*i) = start + ItemRow*i;
        memcpy(file+start+ItemRow*i+ItemBuyPrice, &items[i][1], 8);
    }
    memcpy(expected, file, sizeof(file));
    for (int i=0; i<rows; ++i) memcpy(expected+start+ItemRow*i+ItemSellPrice, &items[i][3], 4);
    CHECK(applySellPrices(file, sizeof(file)) && !memcmp(file, expected, sizeof(file)));
    return 0;
}
