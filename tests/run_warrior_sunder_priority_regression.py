#!/usr/bin/env python3
"""Production Sunder priority preserves emergencies, owner/target legality and native lanes."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];p=root/'src/game/PlayerBots/WarriorTankPolicy.h';s=p.read_text()
fixture='''#include "WarriorTankPolicy.h"\n#include <cassert>\nint main(){using namespace WarriorTankPolicy;\nassert(PrioritizeSunder(true,true,false,true,false,200,100)==SunderAction::Cast);\nassert(PrioritizeSunder(true,true,false,true,true,200,100)==SunderAction::Reserve);\nassert(PrioritizeSunder(true,true,false,true,false,50,100)==SunderAction::Reserve);\nassert(PrioritizeSunder(true,true,true,true,false,200,100)==SunderAction::Skip);\nassert(PrioritizeSunder(true,false,false,true,false,200,100)==SunderAction::Skip);\nassert(PrioritizeSunder(false,true,false,true,false,200,100)==SunderAction::Skip);\nassert(PrioritizeSunder(true,true,false,false,false,200,100)==SunderAction::Skip);}\n'''
with tempfile.TemporaryDirectory() as d:
 q=Path(d)/'case.cpp';q.write_text(fixture);e=Path(d)/'case';subprocess.run(['c++','-std=c++17','-I'+str(p.parent),str(q),'-o',str(e)],check=True);subprocess.run([str(e)],check=True)
print('PASS production Sunder priority: cast/reserve, emergencies, GCD/rage, owner/legality gates')
