# Boss顺序与未验证落点确认（GM助手0.6.6）

当前副本Boss列表不再按NPC ID排序，改用副本目录路线顺序。MC、BWL、Naxx、AQ40按明确遭遇编号；四骑士同9号、AQ三虫同2号/双子同7号，死亡矿井伐木机与斯尼德共号。其余保留现有目录路线先后，分支/可选Boss不存在唯一强制击杀顺序，不将此目录当官方唯一战术路线。列表每页8个NPC条目，编号跨页连续，同场多NPC共用号，Naxx18条目对应15个遭遇。

点击传送先确认并尝试安全点。如果找不到已验证安全落点，服务端仅发BOSSUNSAFE，不移动角色；插件提示可能引怪/卡地形，用户再次确认才发送带当前map/instance的fallback。确认时和服务端再次校验副本/战斗/存活/载具/传送中/队列/遭遇状态及Boss战斗状态，安全点重新可用则仍优先安全点；否则使用当前副本已知Boss真实位置/静态出生点/既有事件锚点。未知位置仍不可凭空传送；未验证不是保证安全。保留返回上次位置的原生Recall记录，没有改变Boss或召唤事件。

旧确认在刷新/切副本后失效，unsafe响应必须匹配当前请求ID/map/instance/epoch且30秒内；二次确认60秒以内。服务端手动GM输入正确上下文fallback是显式管理员操作，不要求一次性nonce；不能宣称server端具备额外令牌过期机制。

## 验收

- 服务端4a9a748完整Release、顺序policy、实际传送动作片段抽取回归及独立评审通过。未改数据库表结构或客户端二进制。
- 真实benilla addon_harness加载0错误/会话0错误，5项BossUI逻辑测试通过：编号、正常确认/取消、unsafe第二确认、旧列表失效和未请求响应保护；既有19项技能/物品等回归也通过。没有真实游戏窗口截图验收。
- 独立原生账号WBSKILLQ1108/角色Wbskillquery（GUID7），仅该夹具升60、开GM进入MC/Naxx，不操作Root、不修改Boss。MC两页10条编号与实际顺序全匹配；Naxx3页18条对应15编号，四骑士同9号。
- Naxx错误instance999999 fallback拒绝；萨菲隆15989当时有安全点，验证安全传送分支。继续选择黑女巫法琳娜15953实际SafePoint失败，首次命令返回BOSSUNSAFE且无Teleport/NewWorld包；明确fallback533/107后实际收到传送包并原生ACK、GPS回读当前地图/实例/坐标。测试账号离线后撤销GM权限，角色夹具改动不等同真人改动。
- 首次原生probe误用.gm on被本服自定义别名拒绝，MC原生入本随后拒绝；改为正式.gmui toggles gm on后通过。保留失败说明，不篡改为第一次即成功。
- 四份macOS/Windows中英文插件目录、四份程序zip与AzerothGM.zip更新0.6.6，替换BossTeleport.lua、AzerothGM.lua和TOC；CRC/hash回读见addon-receipt.json。重开客户端后标题应为0.6.6。
- 部署前已明确提醒将重启；运行进程/二进制哈希/监听回读见server-receipt.json。不是每Boss落点逐点认证，未验证的原位传送可能引怪/落差，需要管理员自行选择。
