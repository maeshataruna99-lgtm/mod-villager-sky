#include "Runtime.h"
#include "ValeRoutes.h"
#include <limits>

namespace vf {
namespace {
using IO = SKSE::SerializationInterface;
constexpr std::uint32_t key = 0x56464A31;
constexpr std::uint32_t guestKey = 0x56464731;
constexpr std::uint32_t schema = 1;
static_assert(std::is_trivially_copyable_v<Snapshot>);

struct Record {
    Snapshot data;
    std::uint32_t checksum;
};

struct GuestRecord {
    GuestRoster data;
    std::uint32_t checksum;
};

template<class T>
std::uint32_t checksum(const T& data)
{
    auto bytes = reinterpret_cast<const unsigned char*>(&data);
    std::uint32_t value = 2166136261u;
    for (size_t i = 0; i < sizeof(data); ++i)
        value = (value ^ bytes[i]) * 16777619u;
    return value;
}

void write(IO* io)
{
    if (!initialized && !locked) return;
    // Preserve the refusal on subsequent saves if state was corrupt.
    if (locked || !Validate(town) || !ValidReferenceIndex(save) || !ValidGuests(town, guests, town.playerHome)) {
        locked = true;
        const std::uint32_t fault = 1;
        REX::WARN("[save] event=write_refused reason=read_only_or_invalid_state marker_written={}",
            io->WriteRecord(key, 0, fault));
        return;
    }
    Record record{};
    std::memcpy(&record.data, &save, sizeof(save));
    record.checksum = checksum(record.data);
    const GuestRecord guestRecord{guests, checksum(guests)};
    if (!io->WriteRecord(key, schema, &record, sizeof(record)) ||
        !io->WriteRecord(guestKey, schema, &guestRecord, sizeof(guestRecord))) {
        locked = true;
        REX::WARN("[save] WriteRecord failed; locking settlement read-only");
    } else {
        REX::INFO("[save] wrote co-save (claimed={}, treasury={}, hour={})",
            town.claimed, town.treasury, town.lastHour);
    }
}

void read(IO* io)
{
    std::uint32_t type, version, length;
    bool seen = false;
    bool guestSeen = false;
    GuestRoster loadedGuests{};
    while (io->GetNextRecordInfo(type, version, length)) {
        if (type == guestKey) {
            GuestRecord record{};
            if (guestSeen || version != schema || length != sizeof(record) ||
                io->ReadRecordData(&record, sizeof(record)) != sizeof(record) ||
                checksum(record.data) != record.checksum) {
                REX::WARN("[save] event=guest_record_invalid length={} version={}", length, version);
                locked = true;
                return;
            }
            guestSeen = true;
            for (size_t i = 0; i < record.data.size(); ++i) {
                const auto id = record.data[i];
                if (!id) continue;
                Form mapped{};
                if (id >= 0xFF000000u || !io->ResolveFormID(id, mapped) || !mapped || mapped >= 0xFF000000u) {
                    REX::WARN("[guest] event=reservation_released reason=reference_unavailable ref={:#x}", id);
                    continue;
                }
                loadedGuests[i] = mapped;
            }
            continue;
        }
        if (type != key || seen) {
            REX::WARN("[save] unexpected record header (type={:#x}, seen={}); locking read-only", type, seen);
            locked = true;
            return;
        }
        if (version != schema || length != sizeof(Record)) {
            REX::WARN("[save] legacy co-save mismatch (version={}, length={}, expected={}); resetting settlement state cleanly",
                version, length, sizeof(Record));
            save = {};
            guests = {};
            initialized = false;
            locked = false;
            return;
        }
        seen = true;
        Record record{};
        if (io->ReadRecordData(&record, sizeof(record)) != sizeof(record) ||
            checksum(record.data) != record.checksum || !Validate(record.data.state) ||
            !ValidReferenceIndex(record.data)) {
            REX::WARN("[save] corrupted co-save data or failed Validate()");
            locked = true;
            return;
        }
        auto resolve = [&](Form& id) {
            if (!id) return;
            Form mapped{};
            if (!io->ResolveFormID(id, mapped) || mapped < 0xFF000000u) {
                REX::WARN("[save] failed to resolve dynamic FormID {:#x} -> {:#x}", id, mapped);
                locked = true;
            } else {
                id = mapped;
            }
        };
        if (auto& marker = record.data.returnMarker; marker) {
            Form mapped{};
            if (io->ResolveFormID(marker, mapped) && mapped >= 0xFF000000u) {
                marker = mapped;
            } else {
                REX::WARN("[travel] event=return_marker_unresolved ref={:#x} fallback=Riverwood", marker);
                marker = 0;
            }
        }
        for (auto& building : record.data.visuals)
            for (auto& ref : building.refs) resolve(ref);
        for (auto& resident : record.data.residents) resolve(resident.ref);
        for (auto& cow : record.data.herd) resolve(cow.ref);
        if (locked || !ValidReferenceIndex(record.data)) {
            locked = true;
            REX::WARN("[save] event=read_refused reason=invalid_reference_mapping");
            return;
        }
        if (!ReserveValeRoutes(record.data.state)) {
            REX::WARN("[route] event=legacy_layout_preserved reason=blocked_corridors");
        }
        save = record.data;
        initialized = true;
        REX::INFO("[save] loaded co-save (claimed={}, treasury={}, hour={})",
            town.claimed, town.treasury, town.lastHour);
    }
    if (guestSeen) {
        if (!seen || !ValidGuests(town, loadedGuests, town.playerHome)) {
            locked = true;
            REX::WARN("[save] event=guest_record_rejected reason=home_or_slot_mismatch");
            return;
        }
        guests = loadedGuests;
        REX::INFO("[save] event=guests_loaded home={} count={}", town.playerHome,
            std::ranges::count_if(guests, [](Form ref){ return ref != 0; }));
    }
}

RE::TESBoundObject* itemForm(Item item)
{
    switch (item) {
    case Item::Gold: return form<RE::TESBoundObject>(0xF, "Skyrim.esm");
    case Item::Timber: return form<RE::TESBoundObject>(0x6F993, "Skyrim.esm");
    case Item::Stone: return form<RE::TESBoundObject>(0x306C, "HearthFires.esm");
    case Item::Wheat: return form<RE::TESBoundObject>(0x4B0BA, "Skyrim.esm");
    case Item::Salt: return form<RE::TESBoundObject>(0x34CDF, "Skyrim.esm");
    case Item::Cheese: return form<RE::TESBoundObject>(0x64B33, "Skyrim.esm");
    default: return nullptr;
    }
}

std::optional<int> countOf(RE::TESBoundObject* item, bool spending)
{
    if (!item || !player()) return {};
    if (item->GetFormID() == 0xF) {
        const auto gold = player()->GetGoldAmount();
        return gold >= 0 ? std::optional<int>{gold} : std::nullopt;
    }
    auto inventory = player()->GetInventory([item](auto& base){return &base == item;});
    auto it = inventory.find(item);
    if (it == inventory.end()) return 0;
    auto& [count, data] = it->second;
    if (count < 0 || !data) return {};
    if (spending && (data->IsQuestObject() || !data->IsOwnedBy(player(), true) || data->IsWorn())) {
        REX::WARN("[exchange] event=item_blocked form={:#x} quest={} worn={} owned={}",
            item->GetFormID(), data->IsQuestObject(), data->IsWorn(), data->IsOwnedBy(player(), true));
        return {};
    }
    return count;
}
}

void registerSave()
{
    auto io = SKSE::GetSerializationInterface();
    io->SetUniqueID(key);
    io->SetSaveCallback(write);
    io->SetLoadCallback(read);
    io->SetRevertCallback([](IO*) { resetSession(); });
}

void reconcile()
{
    const auto op = town.pending;
    if (!op.id || drafting()) return;
    auto count = countOf(itemForm(op.item), false);
    if (!count) {
        REX::WARN("[exchange] event=reconcile_failed tx={} reason=inventory_unavailable", op.id);
        return notify("Transfer suspended. Restore the matching save pair.");
    }
    auto result = static_cast<Quantity>(*count) == op.beforeCount ?
        CancelExchange(town, op.id, *count) : FinishExchange(town, op.id, *count);
    status(result, "Transfer reconciled.");
}

void exchange(Direction direction, Item item, unsigned count, bool deed)
{
    if (!atVale() || !safe() || drafting() || locked || !count || town.pending.id) return;
    auto base = itemForm(item);
    bool spending = deed || direction == Direction::Deposit;
    auto before = countOf(base, spending);
    if (!before || count > INT_MAX || (!spending && count > static_cast<unsigned>(INT_MAX - *before))) {
        REX::WARN("[exchange] event=rejected item={} count={} reason=protected_or_oversized", Name(item), count);
        return notify("Unavailable, protected or oversized stack.");
    }
    auto result = deed ? BeginPaidClaim(town, "Birchwater", *before)
                       : BeginTransfer(town, direction, item, count, *before);
    if (!result) return status(result);
    auto op = town.pending;
    if (op.amount != count || op.item != item || !op.id) {
        REX::WARN("[exchange] pending op mismatch (id={}, amount={}, expected={})", op.id, op.amount, count);
        locked = true;
        return;
    }
    REX::INFO("[exchange] {} {} x{} (deed={}, before={})",
        spending ? "spend" : "grant", Name(item), count, deed, *before);
    if (spending)
        player()->RemoveItem(base, static_cast<int>(count), RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
    else
        player()->AddObjectToContainer(base, nullptr, static_cast<int>(count), nullptr);
    auto after = countOf(base, false);
    if (!after) {
        REX::WARN("[exchange] event=pending tx={} reason=inventory_unavailable", op.id);
        return notify("Transfer suspended. Reconcile from the board.");
    }
    if (*before == *after) {
        const auto cancel = CancelExchange(town, op.id, *after);
        REX::WARN("[exchange] event=no_inventory_delta tx={} cancelled={}", op.id, bool(cancel));
        return notify("Inventory unchanged. Transfer cancelled.");
    }
    const auto finish = FinishExchange(town, op.id, *after);
    REX::INFO("[exchange] event=observed tx={} before={} after={} applied={}", op.id, *before, *after, finish.amount);
    status(finish, deed ? "Deed recorded." : "Transfer recorded.");
}
}
