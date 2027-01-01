-- data for andalus_player.shop (config table, no player rows)
INSERT INTO `shop` (`vnum`, `name`, `npc_vnum`) VALUES (1,'Weapon Shop Dealer',9001),
(2,'Armour Shop Dealer',9002),
(3,'General Store Sales Woman',9003),
(4,'Storekeeper',9005),
(7,'Deokbae',20015),
(6,'Alchemist',20001),
(5,'Fisherman',9009),
(9,'Peddler',20042),
(13,'Alchemy',20001),
(20451,'Zodiac Merchant',20451);
/*!40000 ALTER TABLE `shop` ENABLE KEYS */;
UNLOCK TABLES;

LOCK TABLES `shop_item` WRITE;
/*!40000 ALTER TABLE `shop_item` DISABLE KEYS */;
