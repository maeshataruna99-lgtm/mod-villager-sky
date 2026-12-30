#include "Runtime.h"
#include <limits>

namespace vf {
namespace {
using IO = SKSE::SerializationInterface;
constexpr std::uint32_t key = 0x56464A31;
constexpr std::uint32_t schema = 1;
static_assert(std::is_trivially_copyable_v<Snapshot>);

struct Record {
    Snapshot data;
    std::uint32_t checksum;
};

std::uint32_t checksum(const Snapshot& data)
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
    if (locked || !Validate(town)) {
        const std::uint32_t fault = 1;
        io->WriteRecord(key, 0, fault);
        return;
    }
    Record record{};
    std::memcpy(&record.data, &save, sizeof(save));
    record.checksum = checksum(record.data);
    if (!io->WriteRecord(key, schema, &record, sizeof(record))) {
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
    while (io->GetNextRecordInfo(type, version, length)) {
        if (type != key || seen || version != schema || length != sizeof(Record)) {
            REX::WARN("[save] invalid record header (type={:#x}, version={}, length={}, expected={})",
                type, version, length, sizeof(Record));
            locked = true;
            return;
        }
        seen = true;
        Record record{};
        if (io->ReadRecordData(&record, sizeof(record)) != sizeof(record) ||
            checksum(record.data) != record.checksum || !Validate(record.data.state)) {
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
        resolve(record.data.returnMarker);
        for (auto& building : record.data.visuals)
            for (auto& ref : building.refs) resolve(ref);
        for (auto& resident : record.data.residents) resolve(resident.ref);
        for (auto& cow : record.data.herd) resolve(cow.ref);
        if (locked) return;
        save = record.data;
        initialized = true;
        REX::INFO("[save] loaded co-save (claimed={}, treasury={}, hour={})",
            town.claimed, town.treasury, town.lastHour);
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
    auto inventory = player()->GetInventory([item](auto& base){return &base == item;});
    auto it = inventory.find(item);
    if (it == inventory.end()) return 0;
    auto& [count, data] = it->second;
    if (count < 0 || !data) return {};
    if (spending && (data->IsQuestObject() || !data->IsOwnedBy(player()) || data->IsWorn())) return {};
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
    if (!count) return notify("Transfer suspended. Restore the matching save pair.");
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
    if (!before || count > INT_MAX || (!spending && count > static_cast<unsigned>(INT_MAX - *before)))
        return notify("Unavailable, protected or oversized stack.");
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
    if (!after) return notify("Transfer suspended. Reconcile from the board.");
    if (*before == *after) {
        (void)CancelExchange(town, op.id, *after);
        return notify("Inventory unchanged. Transfer cancelled.");
    }
    status(FinishExchange(town, op.id, *after), deed ? "Deed recorded." : "Transfer recorded.");
}
}
