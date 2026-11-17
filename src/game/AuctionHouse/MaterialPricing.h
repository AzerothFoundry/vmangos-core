#ifndef MATERIAL_PRICING_H
#define MATERIAL_PRICING_H
#include <cstdint>
#include <ctime>
struct AuctionEntry;
namespace MaterialPricing {
void SetBaseline(uint32_t item, uint32_t house, uint32_t basePrice, uint32_t stack, time_t now);
uint32_t ListingPrice(uint32_t item, uint32_t house, uint32_t basePrice, time_t now);
void Listed(uint32_t item, uint32_t house, uint32_t units, time_t now);
void Tick(time_t now);
void ObserveSale(AuctionEntry const* auction, bool expired = false);
}
#endif
