#pragma once
#include <optional>
#include <string>
#include "rolechat/actor/ActorEmote.h"
#include "rolechat/util/JsonUtils.h"
#include "rolechat/actor/ActorScalingPreset.h"

namespace rolechat::actor {
using namespace rolechat::JsonUtils;

class ActorOutfit {
public:
    ActorOutfit(const std::string& character, const std::string& outfit, const std::string& characterPath);

    void setShowname(const std::string& showname) { m_showname = showname;};
    std::string showname() { return m_showname;};

    ActorScalingPreset& outfitOffset() { return m_offsetAlignment; }

    std::optional<std::string>& position();

    const std::vector<ActorEmote>& emotes() const noexcept { return m_emotes; }
    const std::vector<ActorLayer>& layers() const noexcept { return m_layers; }

    void mergeOutfit(ActorOutfit outfit);

private:
    void readEmotes(const JsonData& data, const std::list<std::string>& variations = {});

    std::string m_name = "";
    std::string m_character = "";
    std::string m_showname = "";
    std::string m_path = "";

    std::optional<std::string> m_position;

    bool m_showDesk = true;
    bool m_ignoreOffsets = false;
    std::string m_defaultImage = "";
    std::string m_defaultOutfit = "";

    std::vector<ActorEmote> m_emotes = {};
    std::vector<ActorLayer> m_layers = {};

    ActorScalingPreset m_offsetAlignment = {};
};

} 
