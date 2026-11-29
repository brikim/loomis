# Loomis
Loomis is a collection of services to assist in your Plex and Emby media management.

1. TMDB Sync
* Creates and updates Emby playlists from TMDB movie lists.

Each service can be configured independently. Each service allows for a cron rate on when to run.

## Installing Loomis
Loomis offers a pre-compiled [docker image](https://hub.docker.com/repository/docker/brikim/loomis/general)

### Usage
Use docker compose to run Loomis

### compose.yml
```yaml
---
services:
  loomis:
    image: brikim/loomis:latest
    container_name: loomis
    security_opt:
      - no-new-privileges:true
    environment:
      - TZ=America/Chicago
    volumes:
      - /docker/loomis/config:/config
      - /docker/loomis/logs:/logs
      - /pathToMedia:/media
    restart: unless-stopped
```
> [!NOTE]
> 📝 /media folder can not be read only for all services to function correctly

### Environment Variables
| Env | Function |
| :------- | :------------------------ |
| TZ       | specify a timezone to use |

### Volume Mappings
| Volume | Function |
| :------- | :------------------------ |
| /config  | Path to a folder containing config.yml used to setup Loomis |
| /logs    | Path to a folder to store Loomis log files |
| /media   | Path to your media files. Used by services to monitor your media files |

### Configuration File
A configuration file is required to use Loomis. Create a config.conf file in the volume mapped to /config

#### config.conf
```yaml
{
    "plex": {
        "servers": [
            {
                "server_name": "Server1",
                "url": "http://0.0.0.0:32400",
                "api_key": "",
                "tracker_url": "http://0.0.0.0:0",
                "tracker_api_key": "",
                "media_path": "/media/"
            },
            {
                "server_name": "Server2",
                "media_path": "/media/",
                "url": "http://0.0.0.0:32401",
                "api_key": "",
                "tracker_url": "http://0.0.0.0:0",
                "tracker_api_key": ""
            }
        ]
    },

    "emby": {
        "servers": [
            {
                "server_name": "Server1",
                "url": "http://0.0.0.0:8096",
                "api_key": "",
                "tracker_url": "http://0.0.0.0:0",
                "tracker_api_key": "",
                "media_path": "/media/"
            },
            {
                "server_name": "Server2",
                "url": "http://0.0.0.0:8097",
                "api_key": "",
                "tracker_url": "http://0.0.0.0:0",
                "tracker_api_key": "",
                "media_path": "/media/"
            }
        ],
    },

    "apprise_logging": {
        "enabled": true,
        "url": "http://0.0.0.0:0",
        "key": "apprise",
        "message_title": "Test loomis notification"
    },

    "watch_state_sync": {
        "enabled": true,
        "cron_run_rate": "0 0 */2 * * *",
        "users": [
            {"plex": [{"server": "Server1", "user_name": "User1", "can_sync": true}], "emby": [{"server": "Server1", "user_name": "User1"}, {"server": "Server2", "user_name": "User1"}]},
            {"plex": [{"server": "Server1", "user_name": "User2", "can_sync": false}], "emby": [{"server": "Server1", "user_name": "User2"}, {"server": "Server2", "user_name": "User2"}]}
        ]
    }
}
```

#### Option Descriptions
You only have to define the variables for servers in your system. For plex only define plex_url and plex_api_key in your file. The emby and jellyfin variables are not required.
| Media Server | Function |
| :----------- | :------------------------ |
| plex                 | A list of plex servers used |
| emby                 | A list of emby servers used |

#### Apprise Logging
Not required unless wanting to send Warnings or Errors to Apprise
| Apprise | Function |
| :--------------- | :------------------------ |
| enabled          | Enable the function with 'True' |
| url              | Url including port to your apprise server |
| key              | Apprise key to be used to send notifications |
| message_title    | Title to put in the title bar of the message |

#### TMDB Sync

TMDB playlists are movie-only; no media type needs to be configured. TV and mixed media types, along with TV-only playlist types, are not supported. Each playlist can target Emby servers, Plex movie libraries, or both using its `emby` and `plex` lists. Loomis resolves fetched TMDB movie IDs against each configured library, then creates or updates an Emby playlist or Plex collection with the configured name and TMDB ordering. Plex collections use custom item ordering. Movies not present in a target library are skipped. A dry run performs lookups and reports planned changes without modifying playlists or collections. An optional `refresh_hours` can be configured per playlist to specify the minimum elapsed time in hours between syncs; if the playlist was updated more recently than `refresh_hours`, it is skipped.

Use `type: "discover"` with a `discover` object to filter TMDB's Discover Movie results by keyword, vote metrics, and custom sorting. For example, `{"type":"discover","discover":{"with_keywords":"207317"}}` creates a Christmas-keyword playlist, while `{"type":"discover","discover":{"vote_average_gte":"7.5","vote_count_gte":"300","sort_by":"vote_average.desc","randomize_search":true,"randomize_order":true}}` creates a randomized top-rated movie playlist with a minimum vote count threshold. `with_keywords` and `without_keywords` accept TMDB keyword IDs; multiple IDs may be comma-separated for AND matching or pipe-separated for OR matching. Optional vote filters include `vote_average_gte`, `vote_average_lte` (0.0 to 10.0), `vote_count_gte`, and `vote_count_lte`. Custom ordering can be configured via `sort_by` (e.g. `popularity.desc` (default), `vote_average.desc`, `vote_count.desc`). Set `randomize_search: true` to fetch random non-repeating pages from TMDB and `randomize_order: true` (or `randomize: true`) to shuffle the resulting items for fresh discoveries on each sync. An optional `original_language` (ISO 639-1 code, e.g. `"en"`) can be specified at the playlist level or inside `discover` to filter movies by their original production language at the server level (supported on `discover` and `genre` playlist types). Results are limited by `max_items`.
