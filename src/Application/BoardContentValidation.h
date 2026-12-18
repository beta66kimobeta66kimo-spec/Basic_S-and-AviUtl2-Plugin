#pragma once
#include "Application/DashboardState.h"

namespace Application {
inline bool ValidBoardContent(const DashboardCard& card) {
    return card.content<=BoardContent::Math && card.annotation.size()<=2048 &&
        (card.content==BoardContent::Value)==card.valueRow.has_value() &&
        (!card.valueRow || *card.valueRow!=0) &&
        (card.content==BoardContent::Chart ||
            (!card.boardFilter && !card.localFilter && card.multiDatasetSources.empty()));
}
}
