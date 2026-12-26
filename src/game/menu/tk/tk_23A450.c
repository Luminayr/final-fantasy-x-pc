/* tu_264 0x23a450-0x23c658: medium; ~Tk (config/tu_map.tsv) */
/* Item shop screen (menu TK_MENU_ITEM_SHOP, opened in menu mode TK_MENU_MODE_ITEM_SHOP with the shop number). A state
 * machine reads the price and stock tables from the disc and runs the buy / sell / exit choice, the two item lists
 * and the quantity windows, which move the items and the gil in the save data. A purchase stops at 99 of an item or
 * when the gil runs out. The layout positions and colours come from the TkMn2 sequence data. */
#include "common.h"
#include "ffx/menu_transition.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/status_history.h"
#include "ffx/particle_tables.h"
#include "ffx/menu_popup.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_shop.h"
#include "ffx/globals.h"
#include "ffx/op_pad.h"
#include "ffx/menu_draw.h"

extern s32 g_TkMenuIShopStockSize;
extern s32 g_TkMenuIShopPart3Size;

void TkMn2GetIShopPos(void)
{
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectAshchoplt, g_TkMn2IShopChoPlateRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectAshmojiplt1, g_TkMn2IShopMojiPlate1Rect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectAshnoplt, g_TkMn2IShopBuyListPlateRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRect2shohiplt, g_TkMn2IShop2ShohiPltRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectGomojiplt, g_TkMn2IShopBuySellGilPlateRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectAshscrol, g_TkMn2IShopScrollBarRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectAprplt, &g_TkMn2IShopRowRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectGokei, g_TkMn2IShopBuySellPlateRect);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectGokeiw, g_TkMn2IShopGokeiwRect);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAshgil, g_TkMn2IShopGilPlatePos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAshnoplt, g_TkMn2IShopBuyListPlatePos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosGomojiplt, g_TkMn2IShopBuySellGilPlatePos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAprline, g_TkMn2IShopRowIconOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAprice, g_TkMn2IShopRowPriceOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAshmaru, g_TkMn2IShopBuyListRowOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosAshno, g_TkMenuIShopBuyCountPos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosCgilshape1, g_TkMn2IShopBuySellGilShapeOfs1);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosCgilshape2, g_TkMn2IShopBuySellGilShapeOfs2);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosCgil1, g_TkMn2IShopBuySellPriceOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosCgil2, g_TkMn2IShopBuySellRemainGilOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosGokeiw, g_TkMn2IShopGokeiwPos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPos2shohiplt, g_TkMn2IShop2ShohiPltPos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPos2shiplt, g_TkMn2IShopBuySellItemOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPos2shshape, g_TkMn2IShopBuySellCountIconOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPos2lshohi, g_TkMn2IShopBuySellCountOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPos2rshohi, g_TkMn2IShopBuySellMaxCountOfs);
    g_TkMn2IShopBuyListPlateColor0 = TkMn2SeqGetColor(g_TkMn2IShopSeqColAshnoplt0);
    g_TkMn2IShopBuyListPlateColor1 = TkMn2SeqGetColor(g_TkMn2IShopSeqColAshnoplt1);
    g_TkMn2IShopRowPlateColor0 = TkMn2SeqGetColor(g_TkMn2IShopSeqColAprplt0);
    g_TkMn2IShopRowPlateColor1 = TkMn2SeqGetColor(g_TkMn2IShopSeqColAprplt1);
    g_TkMn2IShop2ShohiPltColor0 = TkMn2SeqGetColor(g_TkMn2IShopSeqCol2shohiplt0);
    g_TkMn2IShop2ShohiPltColor1 = TkMn2SeqGetColor(g_TkMn2IShopSeqCol2shohiplt1);
    g_TkMn2IShopGokeiwColor = TkMn2SeqGetColor(g_TkMn2IShopSeqColGokeiw);
    g_TkMn2IShopGilShapeColor1 = TkMn2SeqGetColor(g_TkMn2IShopSeqColCgilshape1);
    g_TkMn2IShopGilShapeColor2 = TkMn2SeqGetColor(g_TkMn2IShopSeqColCgilshape2);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosItmlplt, g_TkMenuIShopRowPairPos);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosItmrplt, &g_TkMenuIShopRowPairRightX);
    TkMn2SeqGetRect(g_TkMn2IShopSeqRectIscroll, g_TkMenuIShopSellScrollBarRect);
    g_TkMn2IShopBuySellPlateColor0 = TkMn2SeqGetColor(g_TkMn2IShopSeqColMssgwind0);
    g_TkMn2IShopBuySellPlateColor1 = TkMn2SeqGetColor(g_TkMn2IShopSeqColMssgwind1);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosGilstr, g_TkMn2GillPlateValueOfs);
    TkMn2SeqGetPos(g_TkMn2IShopSeqPosGilshape, g_TkMn2GillPlateBaseOfs);
    TkMn2GetCommonPlate(&g_TkMn2IShopBuyListPlate, g_TkMn2IShopSeqRectAshnoplt, g_TkMn2IShopSeqColAshnoplt0, g_TkMn2IShopSeqColAshnoplt1, 0, 0);
    TkMn2GetCommonPlate(&g_TkMn2IShopRowPlate, g_TkMn2IShopSeqRectAprplt, g_TkMn2IShopSeqColAprplt0, g_TkMn2IShopSeqColAprplt1, MENU_SHAPE_ROW_PLATE, MENU_SHAPE_ROW_PLATE_BAR);
    TkMn2GetCommonPlate(&g_TkMn2IShopBuySellPlate, g_TkMn2IShopSeqRectGokei, g_TkMn2IShopSeqColMssgwind0, g_TkMn2IShopSeqColMssgwind1, 0, 0);
    TkMn2GetCommonPlate(&g_TkMn2IShopBuySellGokeiwPlate, g_TkMn2IShopSeqRectGokeiw, g_TkMn2IShopSeqColGokeiw, g_TkMn2IShopSeqColGokeiw, 0, 0);
    TkMn2GetCommonPlate(&g_TkMn2IShopBuySellItemPlate, g_TkMn2IShopSeqRect2shohiplt, g_TkMn2IShopSeqCol2shohiplt0, g_TkMn2IShopSeqCol2shohiplt1, MENU_SHAPE_ROW_PLATE, MENU_SHAPE_ROW_PLATE_BAR);
}

void MenuIShop_Start(void)
{
    u8 *labels[4];
    u8 *help[4];

    MenuIShop_OpenWindow3();
    labels[0] = TkMenuMainMes(SHOP_TEXT_BUY);
    labels[1] = TkMenuMainMes(SHOP_TEXT_SELL);
    labels[2] = TkMenuMainMes(SHOP_TEXT_EXIT);
    help[0] = TkMenuMainHelp(SHOP_TEXT_BUY);
    help[1] = TkMenuMainHelp(SHOP_TEXT_SELL);
    help[2] = TkMenuMainHelp(SHOP_TEXT_EXIT);
    TkMenuOpenSubCmdWindowRect(0, labels, help, 3, SUBCMD_SWITCH_NONE, g_TkMn2IShopChoPlateRect[2]);
    g_TkMenuIShopSelWindow = 0;
    g_TkMenuIShopSellListWindow = 0;
}

int MenuShop_Price(int id)
{
    s64 scaled;

    ShopPrice *price = TkMn2GetExcelData(MENU_ID_INDEX(id), g_TkMenuIShopPriceTable);
    scaled = price->gil;
    scaled *= Get_g_AtelShopRatio();
    scaled /= 100;
    if (scaled == 0) {
        scaled = 1;
    }
    return scaled;
}

int MenuShop_SellPrice(int id)
{
    long long sellPrice;
    ShopPrice *price = TkMn2GetExcelData(MENU_ID_INDEX(id), g_TkMenuIShopPriceTable);

    sellPrice = NkzGetItemSellPrice(g_TkMenuIShopShopId, price->gil);
    return sellPrice;
}

void MenuIShop_CountSlots(void)
{
    ShopStock *stock = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
    int count = 0;
    int i;

    for (i = 0; i < 16; i++) {
        if (stock->ids[i] != MENU_ITEM_NONE && stock->ids[i] != 0) {
            count++;
        } else {
            break;
        }
    }
    g_TkMenuIShopCount = count;
}

void MenuShop_BuyWindowCtrl(Task *window)
{
    s32 *state;
    u16 rep;
    u16 trg;
    int maxCount;
    int affordable;
    int step;
    int price;

    price = MENU_SHOP(window)->price;
    TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    affordable = MsGetGIL() / price;
    maxCount = affordable;
    if (maxCount + MENU_SHOP(window)->owned >= 100) {
        maxCount = 99 - MENU_SHOP(window)->owned;
    }
    step = window->state;
    state = &window->state;
    for (;;) {
        switch (step) {
        case SHOP_CONFIRM_START:
            *state = SHOP_CONFIRM_NEXT;
            return;
        case SHOP_CONFIRM_NEXT:
            step = SHOP_CONFIRM_OPEN;
            continue;
        case SHOP_CONFIRM_OPEN:
            *state = SHOP_CONFIRM_ASK;
            /* fallthrough */
        case SHOP_CONFIRM_ASK:
            if (trg & OP_PAD_CIRCLE) {
                step = SHOP_CONFIRM_ACCEPT;
                continue;
            }
            if (trg & OP_PAD_CROSS) {
                step = SHOP_CONFIRM_REJECT;
                continue;
            }
            if (rep & OP_PAD_DOWN) {
                if (window->selection < 2) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection -= 10;
                if (window->selection > 0) {
                    return;
                }
                window->selection = 1;
                return;
            }
            if (rep & OP_PAD_UP) {
                if (window->selection >= maxCount) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection += 10;
                if (maxCount < window->selection) {
                    window->selection = maxCount;
                }
                return;
            }
            if (rep & OP_PAD_LEFT) {
                if (window->selection < 2) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection -= 1;
                return;
            }
            if (rep & OP_PAD_RIGHT) {
                if (window->selection >= maxCount) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection += 1;
            }
            return;
        case SHOP_CONFIRM_ACCEPT:
            window->selectionStep = 1;
            PLAY_SE(MENU_SE_GIL);
            MsSaveItemUse(MENU_SHOP(window)->item, window->selection);
            MsPayGIL(window->selection * MENU_SHOP(window)->price);
            step = SHOP_CONFIRM_ACCEPTED;
            break;
        case SHOP_CONFIRM_REJECT:
            window->selectionStep = -1;
            PLAY_SE(MENU_SE_CANCEL);
            step = SHOP_CONFIRM_REJECTED;
            break;
        case SHOP_CONFIRM_ACCEPTED:
        case SHOP_CONFIRM_REJECTED:
        default:
            return;
        }
        *state = step;
        return;
    }
}

void MenuShop_DrawBuySellPanel(Task *window) {
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2BuySellWindow(g_TkMn2IShopBuySellPlate.rect[0], g_TkMn2IShopBuySellPlate.rect[1], MENU_SHOP(window)->item, window->selection, window->selection + MENU_SHOP(window)->owned, MENU_SHOP(window)->price, MENU_SHOP(window)->gil);
    TkMn2DrawKickSyncPacket();
}

int MenuShop_BuyWindowCanClose(Task *window) { return 1; }

Task *MenuShop_OpenBuyWindow(Task *listWindow)
{
    Task *window = TkMenuMainAllocWindow();
    ShopStock *stock = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);

    window->layer = 4;
    window->group = 3;
    MENU_SHOP(window)->source = listWindow;
    window->update = MenuShop_BuyWindowCtrl;
    window->draw = MenuShop_DrawBuySellPanel;
    window->canClose = MenuShop_BuyWindowCanClose;
    MENU_SHOP(window)->item = stock->ids[listWindow->selection];
    MENU_SHOP(window)->price = MenuShop_Price(MENU_SHOP(window)->item);
    MENU_SHOP(window)->owned = MsGetSaveItemNum(MENU_SHOP(window)->item);
    MENU_SHOP(window)->gil = MsGetGIL();
    window->selection = 1;
    g_TkMenuIShopBuyWindow = window;
    TkMenuMainRegistWindow(window);
    return window;
}

void TkMenuIShopCloseWindow(void) {
    Task *window;

    if (g_TkMenuIShopBuyWindow) {
        g_TkMenuIShopBuyWindow->closeRequested = 1;
        window = g_TkMenuIShopBuyWindow;
        g_TkMenuIShopBuyWindow = 0;
        window->draw = 0;
    }
}

void MenuShop_SellWindowCtrl(Task *window)
{
    s32 *state = &window->state;
    u16 rep;
    u16 trg;
    int maxCount;
    int step;

    TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    maxCount = MENU_SHOP(window)->owned;
    step = window->state;
    for (;;) {
        switch (step) {
        case SHOP_CONFIRM_START:
            *state = SHOP_CONFIRM_NEXT;
            return;
        case SHOP_CONFIRM_NEXT:
            step = SHOP_CONFIRM_OPEN;
            continue;
        case SHOP_CONFIRM_OPEN:
            *state = SHOP_CONFIRM_ASK;
            /* fallthrough */
        case SHOP_CONFIRM_ASK:
            if (trg & OP_PAD_CIRCLE) {
                step = SHOP_CONFIRM_ACCEPT;
                continue;
            }
            if (trg & OP_PAD_CROSS) {
                step = SHOP_CONFIRM_REJECT;
                continue;
            }
            if (rep & OP_PAD_DOWN) {
                if (window->selection < 2) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection -= 10;
                if (window->selection > 0) {
                    return;
                }
                window->selection = 1;
                return;
            }
            if (rep & OP_PAD_UP) {
                if (window->selection >= maxCount) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection += 10;
                if (maxCount < window->selection) {
                    window->selection = maxCount;
                }
                return;
            }
            if (rep & OP_PAD_LEFT) {
                if (window->selection < 2) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection -= 1;
                return;
            }
            if (rep & OP_PAD_RIGHT) {
                if (window->selection >= maxCount) {
                    return;
                }
                PLAY_SE(MENU_SE_CURSOR);
                window->selection += 1;
            }
            return;
        case SHOP_CONFIRM_ACCEPT:
            window->selectionStep = 1;
            PLAY_SE(MENU_SE_GIL);
            MsSaveItemUse(MENU_SHOP(window)->item, -window->selection);
            MsPayGIL(window->selection * -MENU_SHOP(window)->price);
            step = SHOP_CONFIRM_ACCEPTED;
            break;
        case SHOP_CONFIRM_REJECT:
            window->selectionStep = -1;
            PLAY_SE(MENU_SE_CANCEL);
            step = SHOP_CONFIRM_REJECTED;
            break;
        case SHOP_CONFIRM_ACCEPTED:
        case SHOP_CONFIRM_REJECTED:
        default:
            return;
        }
        *state = step;
        return;
    }
}

void MenuShop_DrawSellPanel(Task *window) {
    int gain;

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    gain = -MENU_SHOP(window)->price;
    TkMn2BuySellWindow(g_TkMn2IShopBuySellPlate.rect[0], g_TkMn2IShopBuySellPlate.rect[1], MENU_SHOP(window)->item, window->selection, MENU_SHOP(window)->owned - window->selection, gain, MENU_SHOP(window)->gil);
    TkMn2DrawKickSyncPacket();
}

int MenuShop_SellWindowCanClose(Task *window) { return 1; }

Task *MenuShop_OpenSellWindow(Task *listWindow)
{
    MenuListRow *row = SYS_TBL;
    Task *window;

    row = &row[listWindow->selection];
    window = TkMenuMainAllocWindow();

    TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
    window->layer = 4;
    window->group = 3;
    MENU_SHOP(window)->source = listWindow;
    window->update = MenuShop_SellWindowCtrl;
    window->draw = MenuShop_DrawSellPanel;
    window->canClose = MenuShop_SellWindowCanClose;
    MENU_SHOP(window)->item = row->id;
    MENU_SHOP(window)->price = MenuShop_SellPrice(row->id);
    MENU_SHOP(window)->owned = MsGetSaveItemNum(row->id);
    MENU_SHOP(window)->gil = MsGetGIL();
    window->selection = 1;
    g_TkMenuIShopSellWindow = window;
    TkMenuMainRegistWindow(window);
    return window;
}

void TkMenuIShopCloseWindow2(void) {
    Task *window;

    if (g_TkMenuIShopSellWindow) {
        g_TkMenuIShopSellWindow->closeRequested = 1;
        window = g_TkMenuIShopSellWindow;
        g_TkMenuIShopSellWindow = 0;
        window->draw = 0;
    }
}

void MenuIShop_BuyWindowCtrl(Task *window)
{
    ShopStock *stock;

    if (g_TkMenuSubCmdWindow0->selectionStep > 0) {
        TkMenuCtrlSelFileWindow(window);
        stock = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
        TkMenuSetHelpMessage(TkMn2GetItemHelp(stock->ids[window->selection]));
    }
}

int MenuShop_CanBuy(int id)
{
    int price = MenuShop_Price(id);

    if (MsGetSaveItemNum(id) >= 99 || MsGetGIL() < price) {
        return 0;
    }
    return 1;
}

void MenuShop_DrawRow(Task *window, int x, int y, int index, int mode, ShopStock *stock)
{
    u16 id;
    int price;
    FlagRec rec;

    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index < 0 || index >= window->itemCount) {
        return;
    }
    id = stock->ids[index];
    price = MenuShop_Price(id);
    rec = g_TkMn2IShopRowPlate;
    rec.rect[0] = x;
    rec.rect[1] = y;
    TkMn2DrawCommonPlateL(&rec);
    TkMn2DrawShapeXY(x + g_TkMn2IShopRowIconOfs[0] + 0x60, y + g_TkMn2IShopRowIconOfs[1], MENU_SHAPE_ROW_LINE_PRICE_A2);
    TkMn2DrawValueSR(x + g_TkMn2IShopRowWidth - g_TkMn2IShopRowPriceOfs[0], y + g_TkMn2IShopRowPriceOfs[1], price, MENU_VALUE_CLUT);
    TkMn2DrawMenuItem(id, x, y, MenuShop_CanBuy(id) == 0);
}

void MenuShop_DrawRows(Task *task, int mode, int firstRow, int dx, int dy, ShopStock *items)
{
    s32 x;
    s32 i;
    s32 y;

    x = dx + g_TkMn2IShopRowRect.x;
    y = dy + g_TkMn2IShopRowRect.y;
    for (i = -1; i < 0xB; i++) {
        MenuShop_DrawRow(task, x, y, i + firstRow, mode, items);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void MenuIShop_BuyListCursor(Task *window, int x, int y) {
    x += 0xC;
    y += 1;
    TkMn2DrawHandCursor(x + g_TkMn2IShopRowRect.x, y + g_TkMn2IShopRowRect.y + ((window->selection - window->firstRow) << 5), 0);
}

void MenuIShop_BuyListDraw(Task *window)
{
    ShopStock *list;
    int countX, countY;
    int y;

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    list = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
    TkMn2DrawCommonWindow(&g_TkMn2IShopBuyListPlate);
    TkMn2DrawSheetCellPlateShade(g_TkMn2IShopMojiPlate1Rect[0], g_TkMn2IShopMojiPlate1Rect[1], MENU_HEAD_STOCK);
    countX = g_TkMn2IShopBuyListPlate.rect[0] + g_TkMn2IShopBuyListRowOfs[0];
    countY = g_TkMn2IShopBuyListPlate.rect[1] + g_TkMn2IShopBuyListRowOfs[1];
    TkMn2DrawShapeXY(countX, countY, MENU_SHAPE_OWNED_A2);
    if (window->selectionStep >= 0) {
        int owned = MsGetSaveItemNum(list->ids[window->selection]);
        TkMn2DrawValueMR(countX + g_TkMenuIShopBuyCountPos[0], countY + g_TkMenuIShopBuyCountPos[1], owned, 0);
    }
    y = g_TkMn2IShopRowRect.y;
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y, 10 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuShop_DrawRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H, list);
    } else {
        TkMn2DrawScissorWipeY(y, 10 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuShop_DrawRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H, list);
        TkMn2DrawScissorWipeY(y, 10 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuShop_DrawRows(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 10 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H, list);
    }
    TkMn2DrawScissorClear();
    if (g_TkMenuSubCmdWindow0->selectionStep > 0 && g_TkMenuSubCmdWindow0->selection != SHOP_LINE_EXIT) {
        MenuIShop_BuyListCursor(window, 0, 0);
    }
    TkMn2DrawVertBar(g_TkMn2IShopScrollBarRect[0], g_TkMn2IShopScrollBarRect[1], g_TkMn2IShopScrollBarRect[2], g_TkMn2IShopScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    TkMn2DrawKickSyncPacket();
}

int MenuIShop_SelWindowCanClose(Task *window) { return 1; }

Task *MenuIShop_OpenSelWindow(void) {
    Task *window;
    u16 count;

    window = TkMenuMainAllocWindow();
    window->group = window->layer = 3;
    window->requiredSelections = 1;
    count = g_TkMenuIShopCount;
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->update = MenuIShop_BuyWindowCtrl;
    window->draw = MenuIShop_BuyListDraw;
    window->canClose = MenuIShop_SelWindowCanClose;
    window->itemCount = count;
    window->selectionStep = -1;
    window->playSound = 0;
    window->extent = 0xA;
    g_TkMenuIShopSelWindow = window;
    TkMenuMainRegistWindow(window);
    TkMn2SeqStartScene((s8 *) g_TkMn2IShopSeqScene18);
    return window;
}

void MenuIShop_CloseSelWindow(void)
{
    Task *window;

    if (g_TkMenuIShopSelWindow) {
        g_TkMenuIShopSelWindow->closeRequested = 1;
        window = g_TkMenuIShopSelWindow;
        window->layer = 2;
        g_TkMenuIShopSelWindow = 0;
        window->draw = 0;
    }
    TkMn2SeqStopScene(g_TkMn2IShopSeqScene18);
}

void MenuIShop_RestartSelWindow(void) {
    if (g_TkMenuIShopSelWindow) {
        TkMenuRestartSelFileWindow(g_TkMenuIShopSelWindow);
    }
}

void MenuIShop_SellWindowCtrl(Task *window)
{
    if (g_TkMenuSubCmdWindow0->selectionStep > 0) {
        TkMn2CtrlSelItemsWindow(window);
    }
}

void MenuItem_DrawRow(Task *window, int x, int y, int index, int mode)
{
    FlagRec rec; /* DEBT(PADDING): not used; MenuItem_DrawGearRow fills the same plate and does not draw it either */
    MenuListRow *row = SYS_TBL;

    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index >= 0 && index < window->itemCount) {
        row += index;
        TkMn2DrawShapeByKind(x, y, MENU_ROW_ITEM | MENU_ROW_LINE_COUNT);
        TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
        if (row->u.choosable != 0) {
            TkMn2DrawValueMR(x + 0xD3, y + 6, MsGetSaveItemNum(row->id), 0);
            TkMn2DrawMenuItem(row->id, x, y, 0);
        }
        TkMn2DrawKickSyncPacket2();
    }
}

void MenuItem_DrawRowPairs(Task *window, int mode, int page, int x, int y)
{
    int i;
    int right = page * 2 - 1;
    int left = page * 2 - 2;

    y += g_TkMenuIShopRowPairPos[1];
    for (i = 0; i < 12; i++) {
        MenuItem_DrawRow(window, x + g_TkMenuIShopRowPairPos[0], y, left, mode);
        left += 2;
        MenuItem_DrawRow(window, x + g_TkMenuIShopRowPairRightX, y, right, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
        right += 2;
    }
}

void MenuIShop_SellWindowCursor(Task *window, int x, int y)
{
    int y0;

    if (window->selection & 1) {
        int x0 = x + 0xC;
        x = x0 + g_TkMenuIShopRowPairRightX;
    } else {
        int x1 = x + 0xC;
        x = x1 + g_TkMenuIShopRowPairPos[0];
    }
    y0 = y + 1;
    y = y0 + g_TkMenuIShopRowPairPos[1];
    TkMn2DrawHandCursor(x, y + ((window->selection / 2 - window->firstRow) << 5), 0);
}

void MenuIShop_DrawSellWindow(Task *window)
{
    int y;

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
    y = g_TkMenuIShopRowPairPos[1];
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y - 4, 10 * MENU_LIST_ROW_H + 4, TK_WIPE_NONE, window->transition);
        MenuItem_DrawRowPairs(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y - 4, 10 * MENU_LIST_ROW_H + 4, TK_WIPE_IN, window->transition);
        MenuItem_DrawRowPairs(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y - 4, 10 * MENU_LIST_ROW_H + 4, TK_WIPE_OUT, window->transition);
        MenuItem_DrawRowPairs(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 10 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    TkMn2DrawVertBar(g_TkMenuIShopSellScrollBarRect[0], g_TkMenuIShopSellScrollBarRect[1], g_TkMenuIShopSellScrollBarRect[2], g_TkMenuIShopSellScrollBarRect[3], window->firstRow, window->extent, (window->itemCount + 1) >> 1);
    if (g_TkMenuSubCmdWindow0->selectionStep > 0 && g_TkMenuSubCmdWindow0->selection != SHOP_LINE_EXIT) {
        MenuIShop_SellWindowCursor(window, 0, 0);
    }
    TkMn2DrawKickSyncPacket();
}

int MenuIShop_SellWindowCanClose(Task *window) { return 1; }

int MenuIShop_UsableByte(Task *window, int index, int action)
{
    MenuListRow *row = SYS_TBL;

    row += index;
    return row->u.choosable;
}
Task *MenuIShop_OpenSellWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    TkMn2RefreshList(TK_LIST_ITEM_SELL);
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->update = MenuIShop_SellWindowCtrl;
    window->draw = MenuIShop_DrawSellWindow;
    window->canClose = MenuIShop_SellWindowCanClose;
    window->check = MenuIShop_UsableByte;
    window->layer = 3;
    window->group = 3;
    window->requiredSelections = 1;
    window->itemCount = TkMn2GetListMax();
    window->selectionStep = 0;
    window->playSound = 0;
    window->extent = 10;
    g_TkMenuIShopSellListWindow = window;
    TkMenuMainRegistWindow(window);
    TkMn2SeqStartScene(g_TkMn2IShopSeqScene9);
    return window;
}

void MenuIShop_CloseSellWindow(void) {
    Task *window;

    if (g_TkMenuIShopSellListWindow) {
        g_TkMenuIShopSellListWindow->closeRequested = 1;
        window = g_TkMenuIShopSellListWindow;
        window->layer = 2;
        g_TkMenuIShopSellListWindow = 0;
        window->draw = 0;
        TkMn2SeqStopScene(g_TkMn2IShopSeqScene9);
    }
}

void MenuIShop_RestartSellWindow(void) {
    if (g_TkMenuIShopSellListWindow) {
        TkMenuRestartWindow(g_TkMenuIShopSellListWindow);
    }
}

void MenuIShop_Window3CtrlNop(Task *window) {
}

void MenuIShop_DrawGil(Task *window)
{
    int gil = MsGetGIL();

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2DrawGillPlate(g_TkMn2IShopGilPlatePos[0], g_TkMn2IShopGilPlatePos[1], gil);
    TkMn2DrawKickSyncPacket();
}

int MenuIShop_Window3CanClose(Task *window) { return 1; }

Task * MenuIShop_OpenWindow3(void)
{
    Task *window = TkMenuMainAllocWindow();

    window->update = MenuIShop_Window3CtrlNop;
    window->draw = MenuIShop_DrawGil;
    window->canClose = MenuIShop_Window3CanClose;
    window->layer = 0x2;
    window->group = 0x3;
    g_TkMenuIShopGilWindow = window;
    TkMenuMainRegistWindow(window);
    return window;
}

void TkMenuIShopCloseWindow3(void) {
    Task *window;

    if (g_TkMenuIShopGilWindow) {
        g_TkMenuIShopGilWindow->closeRequested = 1;
        window = g_TkMenuIShopGilWindow;
        g_TkMenuIShopGilWindow = 0;
        window->draw = 0;
    }
}

/* Steps of the item shop (TkMenuCtrlIShop), in order from 0 */
enum {
    ISHOP_INIT, ISHOP_READ_PRICES, ISHOP_WAIT_PRICES, ISHOP_READ_STOCK, ISHOP_WAIT_STOCK, ISHOP_FRAME_IN,
    ISHOP_RESTART_COMMAND, ISHOP_COMMAND, ISHOP_BUY_OPEN, ISHOP_BUY_RESTART, ISHOP_BUY_LIST, ISHOP_BUY_CHOSEN,
    ISHOP_BUY_BACK, ISHOP_BUY_REFUSED, ISHOP_BUY_REFUSED_WAIT, ISHOP_BUY_COUNT_OPEN, ISHOP_BUY_COUNT, ISHOP_BUY_DONE,
    ISHOP_BUY_CANCELLED, ISHOP_SELL_OPEN, ISHOP_SELL_RESTART, ISHOP_SELL_LIST, ISHOP_SELL_CHOSEN, ISHOP_SELL_BACK,
    ISHOP_SELL_COUNT_OPEN = 0x1A, ISHOP_SELL_COUNT, ISHOP_SELL_DONE, ISHOP_SELL_CANCELLED, ISHOP_CLOSE, ISHOP_FRAME_OUT,
    ISHOP_END
};

/* Checks whether the selected item can be bought, with sound. Returns the next state of TkMenuCtrlIShop. */
static inline int MenuIShop_BuySelected(void)
{
    ShopStock *stock = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);

    if (MenuShop_CanBuy(stock->ids[g_TkMenuIShopSelWindow->selection]) != 0) {
        PLAY_SE(MENU_SE_CURSOR);
        return ISHOP_BUY_CHOSEN;
    }
    PLAY_SE(MENU_SE_ERROR);
    return ISHOP_BUY_REFUSED;
}

/* Says that there is no room or not enough gil for a purchase. */
static inline void ishopSayBuyRefused(void)
{
    ShopStock *stock = TkMn2GetExcelData(g_TkMenuIShopShopId, g_TkMenuIShopStockTable);
    u8 *message;

    if (MsGetSaveItemNum(stock->ids[g_TkMenuIShopSelWindow->selection]) >= 99) {
        message = TkMenuMainMes(SHOP_TEXT_NO_ROOM);
    } else {
        message = TkMenuMainMes(SHOP_TEXT_NO_GIL);
    }
    TkMenuOpenSubCmdWindow(message, 0, 0);
    TOMenuGetYesNoWindow()->layer = 4;
}

void TkMenuCtrlIShop(V5Proc *task)
{
    s32 *state = &task->state;
    int step;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    TOMenuGetControlPadTrg();
    step = task->state;

again:
    switch (step) {
    case ISHOP_INIT:
        g_TkMenuIShopStockSize = TkCdSize(SHOP_FILE_GROUP, SHOP_FILE_ITEM_PRICES);
        g_TkMenuIShopPart3Size = TkCdSize(SHOP_FILE_GROUP, SHOP_FILE_ITEM_STOCK);
        g_TkMenuIShopPriceTable = TOMenuGetAbilitymapWorkAdrs_thunk();
        g_TkMenuIShopStockTable = (ExcelTable *)(TOMenuGetAbilitymapWorkAdrs_thunk() + ((g_TkMenuIShopStockSize + 0x3F) / 64) * 64);
        *state = ISHOP_READ_PRICES;
    case ISHOP_READ_PRICES:
        if (TkCdReadSync(1) != 0) {
            break;
        }
        MENU_READ_AND_SET_STATE(SHOP_FILE_GROUP, SHOP_FILE_ITEM_PRICES, g_TkMenuIShopPriceTable, state, ISHOP_WAIT_PRICES);
        break;
    case ISHOP_WAIT_PRICES:
        if (TkCdReadSync(1) != 0) {
            break;
        }
        *state = ISHOP_READ_STOCK;
        break;
    case ISHOP_READ_STOCK:
        MENU_READ_AND_SET_STATE(SHOP_FILE_GROUP, SHOP_FILE_ITEM_STOCK, g_TkMenuIShopStockTable, state, ISHOP_WAIT_STOCK);
    case ISHOP_WAIT_STOCK:
        if (TkCdReadSync(1) != 0) {
            break;
        }
        MenuIShop_CountSlots();
        TkMn2SetMainFrameRatioDiff(-0x10);
        MenuIShop_Start();
        *state = ISHOP_FRAME_IN;
        step = ISHOP_FRAME_IN;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case ISHOP_FRAME_IN:
        if (TkMn2GetMainFrameRatio() > 0) {
            break;
        }
        *state = ISHOP_COMMAND;
        step = ISHOP_COMMAND;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case ISHOP_RESTART_COMMAND:
        /* EE_PROTO in this file: the original probably had no prototype here: the code keeps $v0 free for an int result. */
        EE_PROTO(int (*)(void), TkMenuRestartSubCmdWindow2)();
        *state = ISHOP_COMMAND;
        step = ISHOP_COMMAND;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case ISHOP_COMMAND:
        switch (g_TkMenuSubCmdWindow0->selection) {
        case SHOP_LINE_BUY:
            if (g_TkMenuIShopSelWindow == 0) {
                MenuIShop_OpenSelWindow();
            }
            MenuIShop_CloseSellWindow();
            break;
        case SHOP_LINE_SELL:
            if (g_TkMenuIShopSellListWindow == 0) {
                MenuIShop_OpenSellWindow();
            }
            MenuIShop_CloseSelWindow();
            break;
        case SHOP_LINE_EXIT:
            break;
        }
        if (g_TkMenuSubCmdWindow0->selectionStep < 0) {
            *state = ISHOP_CLOSE;
            step = ISHOP_CLOSE;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        if (g_TkMenuSubCmdWindow0->selectionStep != 0) {
            switch (g_TkMenuSubCmdWindow0->selection) {
            case SHOP_LINE_BUY:
                *state = ISHOP_BUY_OPEN;
                break;
            case SHOP_LINE_SELL:
                *state = ISHOP_SELL_OPEN;
                break;
            case SHOP_LINE_EXIT:
                *state = ISHOP_CLOSE;
                step = ISHOP_CLOSE;
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            default:
                *state = ISHOP_RESTART_COMMAND;
                break;
            }
        }
        break;
    case ISHOP_BUY_OPEN:
    case ISHOP_BUY_RESTART:
        MenuIShop_RestartSelWindow();
        *state = ISHOP_BUY_LIST;
        break;
    case ISHOP_BUY_LIST:
        if (g_TkMenuIShopSelWindow->selectionStep < 0) {
            *state = ISHOP_BUY_BACK;
            break;
        }
        if (g_TkMenuIShopSelWindow->selectionStep != 0) {
            step = MenuIShop_BuySelected();
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case ISHOP_BUY_CHOSEN:
        *state = ISHOP_BUY_COUNT_OPEN;
        break;
    case ISHOP_BUY_REFUSED:
        ishopSayBuyRefused();
        *state = ISHOP_BUY_REFUSED_WAIT;
        break;
    case ISHOP_BUY_REFUSED_WAIT: {
        Task *yesNo = TOMenuGetYesNoWindow();

        if (yesNo != 0 && yesNo->selectionStep != 0) {
            MENU_CALL_AND_SET_STATE(EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)(), state, ISHOP_BUY_RESTART);
        }
        break;
    }
    case ISHOP_BUY_COUNT_OPEN:
        MenuShop_OpenBuyWindow(g_TkMenuIShopSelWindow);
        *state = ISHOP_BUY_COUNT;
        break;
    case ISHOP_BUY_COUNT:
        if (g_TkMenuIShopBuyWindow->selectionStep < 0) {
            step = ISHOP_BUY_CANCELLED;
        } else if (g_TkMenuIShopBuyWindow->selectionStep != 0) {
            step = ISHOP_BUY_DONE;
        } else {
            break;
        }
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case ISHOP_BUY_DONE:
    case ISHOP_BUY_CANCELLED:
        TkMenuIShopCloseWindow();
        *state = ISHOP_BUY_RESTART;
        break;
    case ISHOP_SELL_OPEN:
    case ISHOP_SELL_RESTART:
        MenuIShop_RestartSellWindow();
        *state = ISHOP_SELL_LIST;
        break;
    case ISHOP_SELL_LIST:
        if (g_TkMenuIShopSellListWindow->selectionStep < 0) {
            *state = ISHOP_SELL_BACK;
            break;
        }
        if (g_TkMenuIShopSellListWindow->selectionStep != 0) {
            PLAY_SE(MENU_SE_CURSOR);
            step = ISHOP_SELL_CHOSEN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case ISHOP_SELL_CHOSEN:
        *state = ISHOP_SELL_COUNT_OPEN;
        break;
    case ISHOP_BUY_BACK:
    case ISHOP_SELL_BACK:
        *state = ISHOP_RESTART_COMMAND;
        break;
    case ISHOP_SELL_COUNT_OPEN:
        MenuShop_OpenSellWindow(g_TkMenuIShopSellListWindow);
        *state = ISHOP_SELL_COUNT;
        break;
    case ISHOP_SELL_COUNT:
        if (g_TkMenuIShopSellWindow->selectionStep < 0) {
            step = ISHOP_SELL_CANCELLED;
        } else if (g_TkMenuIShopSellWindow->selectionStep != 0) {
            step = ISHOP_SELL_DONE;
        } else {
            break;
        }
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case ISHOP_SELL_DONE:
        TkMenuIShopCloseWindow2();
        TkMn2RefreshList(TK_LIST_ITEM_SELL);
        *state = ISHOP_SELL_RESTART;
        break;
    case ISHOP_SELL_CANCELLED:
        TkMenuIShopCloseWindow2();
        *state = ISHOP_SELL_RESTART;
        break;
    case ISHOP_CLOSE:
        MenuIShop_CloseSellWindow();
        MenuIShop_CloseSelWindow();
        MENU_CALL_AND_SET_STATE(TkMn2SetMainFrameRatioDiff(0x10), state, ISHOP_FRAME_OUT);
        break;
    case ISHOP_FRAME_OUT:
        if (TkMn2GetMainFrameRatio() < 0x80) {
            break;
        }
        *state = ISHOP_END;
        break;
    case ISHOP_END:
        TkMenuCloseSubCmdWindow();
        TkMenuMainSleepMenu(TK_MENU_ITEM_SHOP);
        break;
    }
}

void TkMenuIShopDrawDebug(void) {
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2DrawKickSyncPacket();
    TkMenuIShopDebugDraw();
}

void TkMenuIShopLoadLayout(void) { TkMn2GetIShopPos(); TkMn2GetWShopPos(); TkMn2GetStatusPos(); }

void TkMenuIShopActivate(V5Proc *task, int shopId) {
    g_TkMenuIShopShopId = shopId;
    TkMn2SeqStartScene(g_TkMn2IShopSeqScene0);
}

void TkMenuIShopCloseAll(void) {
    TkMenuIShopCloseWindow3();
    TkMenuCloseSubCmdWindow();
    TkMn2SeqStopScene(g_TkMn2IShopSeqScene0);
    TkMn2SeqStopScene(g_TkMn2IShopSeqScene9);
    TkMn2SeqStopScene(g_TkMn2IShopSeqScene18);
}

void TkMenuIShopRemoveNop(void) {
}

void TkMenuIShopDebugDraw(void)
{
    s32 pad;
    s32 rep;
    s32 trg;

    pad = TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    if (TODebugGetPadPrintFlag() != 0) {
        TODapsSetPos(0x138, 0xB0);
        TODapsPrintf(g_TkMenuIShopDebugNewlineStr);
        TODapsPrintf(g_TkMenuIShopDebugMaxFmt, TkMn2GetDrawEndMax());
        TODapsPrintf(g_TkMenuIShopDebugFreeFmt, TkMenuMainCountFreeWindows());
        TODapsPrintf(g_TkMenuIShopDebugTimerFmt, TkMenuGetFrameCount());
        TODapsPrintf(g_TkMenuIShopDebugShopIdFmt, g_TkMenuIShopShopId);
        TODapsPrintf(g_TkMenuIShopDebugRatioFmt, Get_g_AtelShopRatio());
        TODapsPrintf(g_TkMenuIShopDebugPadFmt, pad);
        TODapsPrintf(g_TkMenuIShopDebugPadRepeatFmt, rep);
        TODapsPrintf(g_TkMenuIShopDebugPadTriggerFmt, trg);
        EE_PROTO(s32 (*)(char *, Task *), TkMenuDebugPrintTaskState)(g_TkMenuIShopDebugSubLabel, g_TkMenuSubCmdWindow0);
        EE_PROTO(s32 (*)(char *, Task *), TkMenuDebugPrintTaskState)(g_TkMenuIShopDebugBuyLabel, g_TkMenuIShopSelWindow);
        EE_PROTO(s32 (*)(char *, Task *), TkMenuDebugPrintTaskState)(g_TkMenuIShopDebugSellLabel, g_TkMenuIShopSellListWindow);
        EE_PROTO(s32 (*)(char *, Task *), TkMenuDebugPrintTaskState)(g_TkMenuIShopDebugBuyNumLabel, g_TkMenuIShopBuyWindow);
        TkMenuDebugPrintTaskState(g_TkMenuIShopDebugSellNumLabel, g_TkMenuIShopSellWindow);
        TkMenuDebugPrintProcState(g_TkMenuIShopDebugCtrlLabel, &g_TkMenuIShopProcs);
    }
}
