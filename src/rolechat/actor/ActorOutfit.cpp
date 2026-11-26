#include "rolechat/actor/ActorOutfit.h"
#include "rolechat/util/FileSystem.h"
#include "rolechat/filesystem/RCFile.h"

using namespace rolechat::actor;

ActorOutfit::ActorOutfit(const std::string &character, const std::string &outfit, const std::string &characterPath) : m_name(outfit), m_character(character)
{
    m_path = characterPath + "/outfits/" + outfit;
    std::string jsonPath = m_path + "/outfit.json";

    if(!fs::RCFile::exists(jsonPath))
        return;

    bool validJson = false;
    JsonUtils::JsonData jsonData = JsonUtils::loadFile(jsonPath, validJson);

    if(!validJson)
        return;
    
    if(jsonData.contains("side")) {
      m_position.emplace(jsonData.value("side", "wit"));
    }
    else if(jsonData.contains("position")) {
      m_position.emplace(jsonData.value("position", "wit"));
    }



    m_showname = jsonData.value("showname", "");

    if(jsonData.contains("offsets")) {
      m_offsetAlignment = {"", jsonData["offsets"].value("vertical", 0), jsonData["offsets"].value("scale", 1000), jsonData["offsets"].value("horizontal", 0)};
    }

    if(jsonData.contains("default_rules")) {
      m_defaultImage = jsonData["default_rules"].value("image", "");
      m_defaultOutfit = jsonData["default_rules"].value("outfit", "");
      m_showDesk = jsonData["default_rules"].value("show_desk", true);
      m_ignoreOffsets = jsonData["default_rules"].value("ignore_offsets", false);
    }

    for (const auto& overlayData : jsonData["layers"]) 
    {
        if (!overlayData.is_object()) {
          continue;
        }

        ActorLayer layer;
        const auto& obj = overlayData;

        layer.offsetName = obj.value("name", "");
        layer.spriteOrder = obj.value("order", "");
        layer.blendMode = obj.value("blend_mode", "");
        layer.defaultAsset = obj.value("default", "");

        if(obj.contains("offset")) {
          layer.layerOffset = {
              obj["offset"].value("x", 0),
              obj["offset"].value("y", 0),
              obj["offset"].value("width", 0),
              obj["offset"].value("height", 0)
          };
        }

        
        layer.variationOptions.clear();
        std::string imagePrefix = layer.offsetName == "base_image" ? "outfits/" + outfit + "/" : "";
        if (obj.contains("variations") && obj["variations"].is_array()) 
        {
            for (const auto& val : obj["variations"]) 
            {
              if (val.is_string()) {
                layer.variationOptions.push_back(imagePrefix + val.get<std::string>());
              }
            }
        }

        layer.globalSelection = obj.value("selection_global", false);
        layer.defaultDisabled = obj.value("toggle_disabled", false);
        layer.toggleName = obj.value("toggle", "");

        m_layers.push_back(layer);
    }

    readEmotes(jsonData);
}

std::optional<std::string>& ActorOutfit::position()
{
  return m_position;
}

void ActorOutfit::mergeOutfit(ActorOutfit outfit)
{
  for(const ActorEmote& emote : outfit.emotes()) {
    m_emotes.push_back(emote);
  }

  for(const ActorLayer& layer : outfit.layers()) {
    m_layers.push_back(layer);
  }
}

void ActorOutfit::readEmotes(const JsonData& data, const std::list<std::string>& variations)
{
    for (const auto& emoteData : data["emotes"]) 
    {
        if (!emoteData.is_object()) {
          continue;
        }

        if(emoteData.contains("emotes")) {
          std::string defaultImage = m_defaultImage;
          std::string defaultOutfit = m_defaultOutfit;

          ActorScalingPreset scalingPreset = m_offsetAlignment;

          m_defaultImage = emoteData.value("image", m_defaultImage);
          m_defaultOutfit = emoteData.value("outfit", m_defaultOutfit);
          if(emoteData.contains("offsets")) {
            m_offsetAlignment.horizontalAlign = emoteData["offsets"].value("horizontal", scalingPreset.horizontalAlign);
            m_offsetAlignment.verticalAlign = emoteData["offsets"].value("vertical", scalingPreset.verticalAlign);
            m_offsetAlignment.scale = emoteData["offsets"].value("scale", scalingPreset.scale);
          }
          std::list<std::string> groupVariations = {};

          if (emoteData.contains("variations") && emoteData["variations"].is_array())
          {
            for (const auto& val : emoteData["variations"])
            {
              if (val.is_string()) {
                groupVariations.push_back(val.get<std::string>());
              }
            }
          }


          readEmotes(emoteData, groupVariations);

          m_defaultImage = defaultImage;
          m_defaultOutfit = defaultOutfit;
          m_offsetAlignment = scalingPreset;
          continue;
        }

        std::string sharedOutfit = m_name;

        bool outfitOverride = emoteData.contains("outfit");
        if(outfitOverride) {
          sharedOutfit = emoteData.value("outfit", m_name);
        }
        else if (!m_defaultOutfit.empty()) {
          sharedOutfit = m_defaultOutfit;
        }

        std::string emoteName    = emoteData.value("name", "");
        std::string animName     = emoteData.value("pre", "");
        std::string videoFile    = emoteData.value("video", "");
        std::string soundFile    = emoteData.value("sfx", "");
        std::string sequenceFile = emoteData.value("sequence", "");
        int sfxDelayMs           = emoteData.value("sfx_delay", 0);
        int sfxDelayTicks        = emoteData.value("sfx_delay_ticks", 0);

        std::string outfitPath = sharedOutfit.empty() ? "" : "outfits/" + sharedOutfit + "/";

        ActorEmote emote;
        emote.character     = m_character;
        emote.outfitName    = m_name;
        emote.emoteName     = emoteName;
        emote.comment       = emoteName;
        emote.sequence      = sequenceFile;
        emote.anim          = animName.empty() ? "" : outfitPath + animName;
        emote.scalingSettings = m_offsetAlignment;

        if(emoteData.contains("offsets")) {
          emote.scalingSettings.horizontalAlign = emoteData["offsets"].value("horizontal", m_offsetAlignment.horizontalAlign);
          emote.scalingSettings.verticalAlign = emoteData["offsets"].value("vertical", m_offsetAlignment.verticalAlign);
          emote.scalingSettings.scale = emoteData["offsets"].value("scale", m_offsetAlignment.scale);
        }
        if(m_defaultImage.empty()) {
          emote.dialog        = outfitPath + emoteName;
        }
        else {
          emote.dialog        = outfitPath + m_defaultImage;
        }


        if (emoteData.contains("image")) {
            std::string imageOverride = emoteData.value("image", "");
            if (!imageOverride.empty()) {
                emote.dialog = outfitPath + imageOverride;
            }
        }

        // Optional booleans with fallback
        emote.desk_modifier   = emoteData.contains("desk") ? emoteData.value("desk", false) : m_showDesk;
        emote.ignore_offsets  = emoteData.contains("ignore_offsets") ? emoteData.value("ignore_offsets", false) : m_ignoreOffsets;

        emote.modifier        = 0;
        emote.sound_file      = soundFile;
        emote.sound_delay     = (sfxDelayTicks == 0) ? sfxDelayMs : sfxDelayTicks * 60;
        emote.sound_delay     = std::max(0, emote.sound_delay);
        emote.video_file      = videoFile;

        if(!variations.empty()) {
          ActorLayer layer;
          layer.offsetName = "base_image";
          layer.variationOptions.clear();

          std::string imagePrefix = "outfits/" + emote.outfitName + "/";

          for(const std::string& groupVariation : variations) {
            layer.variationOptions.push_back(imagePrefix + groupVariation);
          }

          layer.globalSelection = true;
          layer.spriteName = emote.dialog;
          emote.emoteOverlays.push_back(layer);
        }

        for (const ActorLayer& layer : m_layers)
        {
          if(layer.offsetName == "base_image")
          {
            ActorLayer newLayer = layer;
            newLayer.spriteName = emote.dialog;
            emote.emoteOverlays.push_back(newLayer);
          }
          else
          {
            // Searches for an object named after the current layer within the current emote object.
            auto it = emoteData.find(layer.offsetName);

            if (it != emoteData.end() && it->is_string()) {
              std::string overlayImage = it->get<std::string>();
              if (!overlayImage.empty()) {
                ActorLayer newLayer = layer;
                newLayer.spriteName = overlayImage;
                emote.emoteOverlays.push_back(newLayer);
              }
            }
            else if (!layer.defaultAsset.empty())
            {
              // If no object was found, here we will create the layer anyway as long as a "default" parameter was provided to the layer.
              ActorLayer newLayer = layer;
              newLayer.spriteName = layer.defaultAsset;
              emote.emoteOverlays.push_back(newLayer);
            }

          }
        }

        m_emotes.push_back(emote);

    }
}
