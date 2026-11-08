# GM战斗中群体复活

GM助手0.6.9 → 组队机器人 → 群体复活（战斗可用）。按钮只请求预览，显示当前队伍、同地图/实例可复活数量，再由GM明确确认。切换地图/队伍或过期会使旧UI确认失效，服务端再次验证当前实例，禁止跨地图拉人。

服务端ac8af21，入口raidtools revive preview／raidtools revive confirm MAP INSTANCE，限存活管理员、当前副本组队、非战场/决斗/载具/传送中；允许战斗。活着、离线、不同地图/实例、传送中的成员跳过。bot用原生ResurrectPlayer(0.5)恢复50%血蓝、SpawnCorpseBones、AutoReSummonPet，仅持久bot保存；真人收到原生复活请求，不强制复活，不覆盖已有请求。不调用22012、不重置Boss战斗、不改变其它队伍或NPC。

预览不更改角色；结果分别显示实际复活bot数、真人请求数及跳过数，不把发请求当真人已接受。服务端手动确认是明确GM操作，带当前map/instance，不声称具备额外一次性token或固定预览名单快照。

## 验证

- 完整Release、独立代码评审及实际生产Run适配器回归通过：preview无mutation、临时不Save、持久Save、真人请求与已有请求、上下文/离线/活着/幂等及战斗允许。修复候选入世界之前提前读取GetMap的问题。
- 3项实际Lua按钮回归通过，取消不复活、确认准确instance、无人可复活不发confirm。原19技能、5消耗品、3地区分类、5Boss回归通过；无真实窗口截图验收。
- 原生专用账号WBSKILLQ1108/GUID7在RFC389实例103，与4名自己召唤的临时队友和临时NPC8680进入战斗，原生.die只选该4名bot。skills inspect回读combat1，预览eligible4，错误instance999999拒绝，正确confirm实际返回bots4，随后PARTYSTATS四名currentHealth均>0。临时NPC.die、移除该账号4队友、离线/恢复gm0。未复活或修改Root。50%瞬时值可能被战斗与自动治疗马上改变，不能把之后HP数字当精确50%快照。
- 真人原生确认包分支目前仅适配器覆盖，没有第二真人接受/拒绝E2E。本轮没有主动操作其他真实玩家以制造证明。
- 服务重启前已告知用户，部署运行hash0d537f72.. PID58207active/NRestarts0；完整收据另附。插件安装四份中英文Mac/Win目录+4程序zip+GMzip内容/CRC/hash回读通过；重开客户端标题0.6.9。

这属于明确GM调试功能，会显著改变副本战斗难度。没有自动触发战复或永久修改角色职业技能，没有数据库表结构变更。
