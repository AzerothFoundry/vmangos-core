#pragma once
namespace PKRouteProgressPolicy {
// Backoff gaps are not physical progress and must never renew a stall deadline.
inline bool Reset(bool goalChanged,unsigned progressAt,bool stillWithinProgressRadius){return goalChanged||!progressAt||!stillWithinProgressRadius;}
}
