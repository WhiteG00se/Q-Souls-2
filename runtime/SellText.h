#pragma once

// Bonfire rows and confirmation texts for Sell Duplicates and Upgrade Equipment.
typedef struct {
    const wchar_t *items, *duplicates, *question, *souls, *yes, *no;
    const wchar_t *upgrade, *upgradeQuestion, *upgradeCount;
} SellText;

static inline const SellText *sellText(unsigned language)
{
    // Same order as levelTitle.
    static const SellText texts[] = {
        {L"アイテムを売る", L"重複品を売る",
         L"重複した装備を売却しますか？\n防具と盾は各1個、武器は各2個を残します。\n強化値の高いものを優先して残します。\n装備中のものは売らず、残す数に含みます。\n変質が異なるものは別の品として扱います。", L"ソウル", L"はい", L"いいえ",
         L"装備を強化する",
         L"所持中の装備を強化しますか？\n同じ強化素材を使う所持装備の\n最高強化値まで一括強化します。\n素材とソウルは消費しません。\nアイテムボックスの装備は対象外です。", L"対象数"},
        {L"Sell Items", L"Sell Duplicates",
         L"Sell duplicate equipment?\nKeeps 1 of each armor piece and shield,\n2 of each weapon, most upgraded first.\nEquipped items are kept and count as copies.\nDifferent infusions are different items.", L"Souls", L"Yes", L"No",
         L"Upgrade Equipment",
         L"Upgrade carried equipment?\nRaises each item to the highest level\nof carried gear using the same materials.\nNo materials or souls are used.\nItems in the Item Box are skipped.", L"Items"},
        {L"Vendre des objets", L"Vendre les doublons",
         L"Vendre l'équipement en double ?\nGarde 1 armure et bouclier, 2 armes de chaque,\nles plus améliorés d'abord.\nL'équipement porté est gardé et compte.\nUne autre infusion est un autre objet.", L"Âmes", L"Oui", L"Non",
         L"Améliorer l'équipement",
         L"Améliorer l'équipement porté ?\nMonte chaque pièce au plus haut niveau\nde l'équipement aux mêmes matériaux.\nAucun matériau ni âme consommés.\nLe coffre d'objets est ignoré.", L"Objets"},
        {L"Gegenstände verkaufen", L"Duplikate verkaufen",
         L"Doppelte Ausrüstung verkaufen?\nBehält je 1 Rüstungsteil und Schild, je 2 Waffen,\nhöchste Verstärkung zuerst.\nAngelegtes bleibt und zählt als Exemplar.\nAndere Infusionen gelten als andere Gegenstände.", L"Seelen", L"Ja", L"Nein",
         L"Ausrüstung verstärken",
         L"Getragene Ausrüstung verstärken?\nBringt jedes Stück auf die höchste Stufe\nvon Ausrüstung mit gleichem Material.\nVerbraucht weder Material noch Seelen.\nDie Objektkiste wird übersprungen.", L"Gegenstände"},
        {L"Vendi oggetti", L"Vendi duplicati",
         L"Vendere l'equipaggiamento duplicato?\nTiene 1 armatura e scudo, 2 armi per tipo,\nprima i più potenziati.\nGli oggetti equipaggiati restano e contano.\nInfusioni diverse sono oggetti diversi.", L"Anime", L"Sì", L"No",
         L"Potenzia equipaggiamento",
         L"Potenziare l'equipaggiamento portato?\nPorta ogni pezzo al livello più alto\ndegli oggetti con gli stessi materiali.\nNon consuma materiali né anime.\nLa Cassa oggetti viene ignorata.", L"Oggetti"},
        {L"Vender objetos", L"Vender duplicados",
         L"¿Vender el equipo duplicado?\nConserva 1 armadura y escudo, 2 armas de cada tipo,\nprimero lo más mejorado.\nLo equipado se conserva y cuenta como copia.\nOtra infusión es otro objeto.", L"Almas", L"Sí", L"No",
         L"Mejorar equipo",
         L"¿Mejorar el equipo llevado?\nSube cada pieza al nivel más alto\ndel equipo que usa los mismos materiales.\nNo consume materiales ni almas.\nLa caja de objetos se omite.", L"Objetos"},
        {L"아이템 판매", L"중복 장비 판매",
         L"중복 장비를 판매하시겠습니까?\n방어구와 방패는 1개씩, 무기는 2개씩 남깁니다.\n강화 수치가 높은 것부터 남깁니다.\n장착 중인 장비는 팔지 않고 남길 수에 포함합니다.\n변질이 다르면 다른 아이템으로 취급합니다.", L"소울", L"예", L"아니요",
         L"장비 강화",
         L"소지 중인 장비를 강화하시겠습니까?\n같은 강화 재료를 쓰는 소지 장비의\n최고 강화 수치까지 일괄 강화합니다.\n재료와 소울은 소모되지 않습니다.\n아이템 박스의 장비는 제외됩니다.", L"장비 수"},
        {L"出售物品", L"出售重複裝備",
         L"要出售重複的裝備嗎？\n防具和盾牌各保留1件，武器各保留2件，\n優先保留強化等級高的。\n已裝備的物品不會出售，並計入保留數量。\n質變不同視為不同物品。", L"靈魂", L"是", L"否",
         L"強化裝備",
         L"要強化隨身裝備嗎？\n將每件裝備強化至使用相同材料的\n隨身裝備的最高等級。\n不消耗材料和靈魂。\n置物箱中的裝備不受影響。", L"裝備數"},
        {L"Продать предметы", L"Продать дубликаты",
         L"Продать дубликаты снаряжения?\nОстаётся по 1 доспеху и щиту, по 2 оружия,\nсначала самые улучшенные.\nНадетое остаётся и считается копией.\nДругая инкрустация — другой предмет.", L"Души", L"Да", L"Нет",
         L"Улучшить снаряжение",
         L"Улучшить носимое снаряжение?\nПоднимает каждый предмет до макс. уровня\nснаряжения с теми же материалами.\nМатериалы и души не расходуются.\nЯщик предметов не затрагивается.", L"Предметы"},
        {L"Sprzedaj przedmioty", L"Sprzedaj duplikaty",
         L"Sprzedać zduplikowany ekwipunek?\nZostaje po 1 części zbroi i tarczy, po 2 sztuki broni,\nnajpierw najbardziej ulepszone.\nZałożone rzeczy zostają i liczą się jako sztuki.\nInna infuzja to inny przedmiot.", L"Dusze", L"Tak", L"Nie",
         L"Ulepsz ekwipunek",
         L"Ulepszyć niesiony ekwipunek?\nPodnosi każdy przedmiot do najwyższego\npoziomu sprzętu o tych samych materiałach.\nNie zużywa materiałów ani dusz.\nSkrzynia przedmiotów jest pomijana.", L"Przedmioty"},
        {L"Vender itens", L"Vender duplicatas",
         L"Vender equipamento duplicado?\nMantém 1 armadura e escudo, 2 armas de cada tipo,\nprimeiro os mais aprimorados.\nItens equipados são mantidos e contam como cópias.\nOutra infusão é outro item.", L"Almas", L"Sim", L"Não",
         L"Aprimorar equipamento",
         L"Aprimorar o equipamento carregado?\nEleva cada item ao maior nível\nde equipamento com os mesmos materiais.\nNão consome materiais nem almas.\nA Caixa de Itens é ignorada.", L"Itens"},
        {L"Vender objetos", L"Vender duplicados",
         L"¿Vender el equipo duplicado?\nConserva 1 armadura y escudo, 2 armas de cada tipo,\nprimero lo más mejorado.\nLo equipado se conserva y cuenta como copia.\nOtra infusión es otro objeto.", L"Almas", L"Sí", L"No",
         L"Mejorar equipo",
         L"¿Mejorar el equipo llevado?\nSube cada pieza al nivel más alto\ndel equipo que usa los mismos materiales.\nNo consume materiales ni almas.\nLa caja de objetos se omite.", L"Objetos"}
    };
    return &texts[language < ARRAYSIZE(texts) ? language : 1];
}
