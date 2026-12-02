-- Hero Defense na WotLK: zmeny dat z changelogu 12. Soubor jde spustit opakovane.

-- Stavebni faze pred prvni vlnou i mezi vlnami 60 s (backlog 69; driv 45 a 30 s). Hraci ji zkrati
-- tlacitkem READY: kdyz ho zmacknou vsichni, dalsi vlna zacne hned.
UPDATE `hd_config` SET `value` = 60 WHERE `name` IN ('first_build_s', 'build_s');
