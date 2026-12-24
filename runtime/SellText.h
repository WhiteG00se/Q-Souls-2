#pragma once

// Bonfire rows and the "Sell Duplicates" question.
typedef struct { const wchar_t *items, *duplicates, *question, *souls, *yes, *no; } SellText;

static inline const SellText *sellText(unsigned language)
{
    // Same order as levelTitle.
    static const SellText texts[] = {
        {L"アイテムを売る", L"重複品を売る",
         L"重複した装備を売却しますか？\n防具と盾は各1個、武器は各2個を残します。\n強化値の高いものを優先して残します。\n装備中のものは売らず、残す数に含みます。\n変質が異なるものは別の品として扱います。", L"ソウル", L"はい", L"いいえ"},
        {L"Sell Items", L"Sell Duplicates",
         L"Sell duplicate equipment?\nKeeps 1 of each armor piece and shield,\n2 of each weapon, most upgraded first.\nEquipped items are kept and count as copies.\nDifferent infusions are different items.", L"Souls", L"Yes", L"No"},
        {L"Vendre des objets", L"Vendre les doublons",
         L"Vendre l'équipement en double ?\nGarde 1 armure et bouclier, 2 armes de chaque,\nles plus améliorés d'abord.\nL'équipement porté est gardé et compte.\nUne autre infusion est un autre objet.", L"Âmes", L"Oui", L"Non"},
        {L"Gegenstände verkaufen", L"Duplikate verkaufen",
         L"Doppelte Ausrüstung verkaufen?\nBehält je 1 Rüstungsteil und Schild, je 2 Waffen,\nhöchste Verstärkung zuerst.\nAngelegtes bleibt und zählt als Exemplar.\nAndere Infusionen gelten als andere Gegenstände.", L"Seelen", L"Ja", L"Nein"},
        {L"Vendi oggetti", L"Vendi duplicati",
         L"Vendere l'equipaggiamento duplicato?\nTiene 1 armatura e scudo, 2 armi per tipo,\nprima i più potenziati.\nGli oggetti equipaggiati restano e contano.\nInfusioni diverse sono oggetti diversi.", L"Anime", L"Sì", L"No"},
        {L"Vender objetos", L"Vender duplicados",
         L"¿Vender el equipo duplicado?\nConserva 1 armadura y escudo, 2 armas de cada tipo,\nprimero lo más mejorado.\nLo equipado se conserva y cuenta como copia.\nOtra infusión es otro objeto.", L"Almas", L"Sí", L"No"},
        {L"아이템 판매", L"중복 장비 판매",
         L"중복 장비를 판매하시겠습니까?\n방어구와 방패는 1개씩, 무기는 2개씩 남깁니다.\n강화 수치가 높은 것부터 남깁니다.\n장착 중인 장비는 팔지 않고 남길 수에 포함합니다.\n변질이 다르면 다른 아이템으로 취급합니다.", L"소울", L"예", L"아니요"},
        {L"出售物品", L"出售重複裝備",
         L"要出售重複的裝備嗎？\n防具和盾牌各保留1件，武器各保留2件，\n優先保留強化等級高的。\n已裝備的物品不會出售，並計入保留數量。\n質變不同視為不同物品。", L"靈魂", L"是", L"否"},
        {L"Продать предметы", L"Продать дубликаты",
         L"Продать дубликаты снаряжения?\nОстаётся по 1 доспеху и щиту, по 2 оружия,\nсначала самые улучшенные.\nНадетое остаётся и считается копией.\nДругая инкрустация — другой предмет.", L"Души", L"Да", L"Нет"},
        {L"Sprzedaj przedmioty", L"Sprzedaj duplikaty",
         L"Sprzedać zduplikowany ekwipunek?\nZostaje po 1 części zbroi i tarczy, po 2 sztuki broni,\nnajpierw najbardziej ulepszone.\nZałożone rzeczy zostają i liczą się jako sztuki.\nInna infuzja to inny przedmiot.", L"Dusze", L"Tak", L"Nie"},
        {L"Vender itens", L"Vender duplicatas",
         L"Vender equipamento duplicado?\nMantém 1 armadura e escudo, 2 armas de cada tipo,\nprimeiro os mais aprimorados.\nItens equipados são mantidos e contam como cópias.\nOutra infusão é outro item.", L"Almas", L"Sim", L"Não"},
        {L"Vender objetos", L"Vender duplicados",
         L"¿Vender el equipo duplicado?\nConserva 1 armadura y escudo, 2 armas de cada tipo,\nprimero lo más mejorado.\nLo equipado se conserva y cuenta como copia.\nOtra infusión es otro objeto.", L"Almas", L"Sí", L"No"}
    };
    return &texts[language < ARRAYSIZE(texts) ? language : 1];
}
