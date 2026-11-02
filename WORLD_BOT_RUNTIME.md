# 持久世界机器人：交付草稿

只登录预先创建的专用普通WB账号角色，不建表、不修改schema、不提升GM。每个账号名必须是WB加12位大写十六进制，角色GUID、account_id、create_time、种族职业必须匹配档案；当前realm/-1有效account_access须普通权限。不得拿Root/PLAYER代替。默认配置文件缺失/无效则不增员。

## 文件接口

默认etc目录 `/workspace/vmangos/_install/etc`：

- `world-bots.json`：`schema_version:1,enabled:false,revision:1,population:{max_online:320,grinding_per_slot:1,slot_targets:{},level60_max_online:50,level60_session_min_seconds:10800,level60_session_max_seconds:18000,level60_cooldown_seconds:1800,orgrimmar_duel:8,ironforge_duel:8,city_ambient_per_capital:4,city_production_per_capital:4}`。
- `world-bot-profiles.json`：`schema_version:1,profiles:[...]`。每项沿用 `id,char_guid,account_id,created_at,race,class_id,band_min,band_max,seed_level,map,x,y,z,radius,purpose,city`；新增 `spec_id,gear_id` 为原生premade模板ID。city_duel必须提供这两个ID，模板须60级、同职业职责，不能把现有PvE模板称为PvP毕业。档案坐标是步行目标，不是登录传送指令。
- `world-bot-routes.json`、`world-bot-camps.tsv`、`world-bot-support.tsv`：导出路径、营地及真实训练师/商人/修理点。支持点TSV列为entry map zone flags trainerClass faction x y z orientation；无合法服务目的地会明确等待，不伪报已学习或生产。
- run目录 `world-bots-status.json` 每5秒原子写；`world-bots-initialized.json` 保存一次性初始化identity ledger。附加状态是文件/内存，不引入新数据库。

一期必须先paused、小批原生验收，再逐级启用，不能直接启动320角色。每5秒至多尝试一个原生登录；loading占准入配额，但status的level60实际在线与reserved分开。状态明确返回满级pool、eligible_offline、deficit，不够角色不伪称在线50。

## 保存与人口轮换

未满级按race/class/current-level档位补缺，满级池独立目标50，城门缺职业优先、其次其他满级，候选打乱；总max_online仍有效。满级每角色首次ready独立抽3–5小时会话（默认均值4小时），到期后安全保存退出，冷却默认1800秒后可再次随机选中。配置min/max可调整，测试下限60秒；满级target范围0–50。

真人组队（包括保守处理的未知离线队友）、战斗、决斗、BG、副本、死亡、传送、施法期间均延后退出。自然升级或受保护活动可能临时超过目标；只停止新满级准入，不强退真人队友。删除档案也保留受保护withdrawn角色可见直到安全退出，不因网页改配置强退。会话与冷却计时为进程内状态，重启重新抽会话；角色本身仍是原持久角色。

WorldBot特有AllowsPersistentSave=true贯穿登录m_saveDisabled例外、Mgr正常移除、Session OFFLINE/析构LogoutPlayer(save=true)，并每60秒SaveToDB。临时Party/BG默认false不变；强杀/崩溃可能丢最近未保存进度，不承诺崩溃零丢失。

## 初次角色与配装

Bootstrap仅接受level1、无额外背包的新角色，一次性给予seed等级、4个16格包、2000金及基础职业解锁。这是配置初始化资源，不是自然赚得。seed阶段使用原生SaveToDB可选同步提交参数，真实commit成功即写seed identity标；preset验证采用独立preset:identity:spec:gear阶段标。预设失败重登只恢复同一固定预设，逐件查找已有物品/附魔，缺件才补，绝不重复seed钱包/4包。旧版seed已保存但ledger未写的精确level/XP/2000G/4个4500包快照仅在专用WB身份下观察恢复，不归一化。

应用显式city预设仅限此专用WorldBot及待完成预设恢复，原生模板可能补该bot的必要穿戴资格，绝不作用真人。原装备正常入包；已验证重登不重复发装；待验证恢复也复用已有匹配物品。hunter仅此预设初始化默认200发19316箭，先检查弓/弩、CanUseAmmo与SetAmmo结果。逐次实查模板法术覆盖及装备ID/永久附魔，status给preset_verified和逐槽equipment（slot=item:enchant）；缺件/资格失败不伪报毕业。仅比较指定模板不能证明绝对最优，模板质量需独立审核。

## 决斗、可见性与活动

沿用原生决斗请求/三秒倒计时/完成流程。收到真人请求先处理，并保留60秒不自动与bot再配对的窗口；已经进行的原生决斗不强制中断，无法同时接受第二场。自动只挑战同阵营、登记在城门场地、60级、恢复充分的bot，随机选合法候选，不自动挑战真人。血99%、蓝95%、宠物95%等恢复沿用原PartyBot的triggered食物/饮水光环，不是物品消耗经济闭环；恢复45秒未完成会取消邀请。

正式决斗以原生旗帜为中心，超过60码尝试沿合法navmesh走回10码内，不传送；返回路径每个点须在max(当前旗距,70码)包络内，避免导航绕出75码；原生75码超界、回70码解除、10秒未回判逃跑保持不变。无可达路径则不作弊，仍接受原生输赢。服务/满级漫游只使用GetRandomPoint+PATHFIND_NORMAL和正常MovePoint，无坐标抖动跨崖、假跳跃。满级漫游不是生产/钓鱼实现。

/who仅增加真实WorldBotAI例外，保持PlayerBot.ShowInWhoList=0不暴露临时bot；原有阵营、GM及who过滤继续有效。私聊走正常会话但没有智能回复；不会自动加入世界频道或刷屏。/who名单与世界频道不是同一功能。

## 验证边界

已完成隔离稳定提交整合、对象编译及共用生产策略fixture（安全退出、计时回绕、准入/档位、随机独立时长、城门优先、缺额、回中心迟滞）。共享PvP runtime接线由另一作者实施，不能把已写World代码称为已上线PvP。跨大陆交通、完整BG导航/场景换装、生产/钓鱼不由此草稿保证。必须分别验收原生登录、who、移动、战斗/决斗、保存重登及真实轮换。

## 当前数据库引擎与恢复边界

已实际核对characters、character_inventory、character_spell为MyISAM，item_instance为InnoDB。同步SaveToDB只返回本次SQL执行/commit的真实结果，**不意味着这些既有混引擎表能原子回滚**。SQL失败或进程中断可能留下库存引用而物品实例已回滚，或把装备由原生加载检查退回邮件；不能只凭ledger true宣称角色完整。实际模板/库存/法术及自有邮件必须读回核实，不能删角色、重建或清零掩盖失败。

原生GUID池按item_instance空洞复用ID，悬空inventory/mail/auction引用会造成新物品再次撞主键。只允许针对已确认身份的WB角色、备份后精确修复有证据的损坏引用或恢复原邮件物品；不得全局删除真人数据。修复后仍须用相同持久角色完成native重登、缺件/法术验证和保存测试。
