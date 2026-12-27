#pragma once

static inline const wchar_t *armorLabel(unsigned language)
{
    // Same order as Scholar's message directory table at 0x1588140.
    static const wchar_t *const labels[] = {
        L"防具の最適化", L"Optimize Armor",
        L"Optimiser l'armure", L"Rüstung optimieren",
        L"Ottimizza armatura", L"Optimizar armadura",
        L"방어구 최적화", L"最佳化護甲",
        L"Оптимизировать броню", L"Optymalizuj zbroję",
        L"Otimizar armadura", L"Optimizar armadura"
    };
    return labels[language < ARRAYSIZE(labels) ? language : 1];
}
