# 副本外斯克拉姆进战斗崩溃

服务器在北京时间2026-11-09 00:52:39发生SIGSEGV并于00:52:49自动重启。它不同于此前主动部署的systemctl restart；服务NRestarts1是真实异常，不归为正常部署。

原生日志栈地址经当前二进制符号/汇编核对，落在boss_skeramAI::Aggro的m_pInstance->GetMap()->GetPlayersCountExceptGMs()。堆栈经过Creature入战斗、MoveInLineOfSight、SummonCreature、Spell::EffectSummonWild与Player::Update；只能证明一次玩家法术更新链触发NPC召唤/进战斗，不能仅凭堆栈认定Root或某账号操作，也不能说由新站位函数直接造成。

脚本实例控制器在副本外为空，其余SetData/GetData已检查，唯1.12近战人数阈值计算未检查。e2f9ed7将人数来源改为生物实际所在地图m_creature->GetMap()，保留正常AQ实例状态和镜像/重复进战斗/旧补丁行为。不禁止强学，不封NPC技能，不改变所有怪物AI。

实际Aggro函数抽取回归覆盖NULL实例、正常团本、镜像、重复进战斗、1.12前分支；构建和独立评审通过。发布前已通知重启。

发布后专用WBSKILLQ1108/GUID7原生进入map1海加尔，开god但关闭GM模式，临时召唤15263并进入战斗。会话继续收到数据、GPS回读正常；随后开启GM、对该临时召唤.die并退出。原生测试通过，没有更改Root、永久出生点或数据库表结构。该复现只覆盖原始空实例触发路径，不保证所有Boss/NPC法术在地图外都有完整脚本支持。

部署后PID4161 active/NRestarts0，runninghashd28945b5ab4ea4a55608fcbe383a812a86e806b7459aaf962c8c5ef130822e61；测试后未见新的SEGV记录。以receipt.json为准，后续仍需长期监控。
