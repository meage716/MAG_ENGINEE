<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.10.2" name="dungeon" tilewidth="16" tileheight="16" tilecount="16" columns="8">
 <image source="dungeon_tiles.png" width="128" height="32"/>
 <tile id="1"><properties><property name="solid" type="bool" value="true"/></properties></tile>
 <tile id="2"><properties><property name="floor" value="grass"/></properties></tile>
 <tile id="3">
  <properties><property name="trigger" value="water"/></properties>
  <animation><frame tileid="3" duration="200"/><frame tileid="5" duration="200"/></animation>
 </tile>
 <tile id="4"><properties><property name="hide" type="bool" value="true"/></properties></tile>
 <tile id="6"><properties><property name="ladder" type="bool" value="true"/></properties></tile>
</tileset>
