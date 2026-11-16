#pragma once

#include <vector>
#include "exchange/Order.hpp"
#include "exchange/Trade.hpp"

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