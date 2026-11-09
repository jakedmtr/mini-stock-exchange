#pragma once

#include "exchange/Trade.hpp"
#include <vector>

namespace exchange
{

enum class SubmissionStatus
{
    Accepted,
    RejectedInvalid,
    RejectedDuplicate
};

struct SubmissionResult
{
    SubmissionStatus status;
    std::vector<Trade> trades;
    Quantity resting_quantity;
};

} // namespace exchange