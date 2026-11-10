from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/WorldBotPKTask.cpp').read_text()
assert 'bool fresh=' not in s
assert 'PKRouteProgressPolicy::Reset(changed,t.progressAt' in s
start=s.index('if(!PKNativeLeg(me,x,y,z,routeReason))')
end=s.index('bool ok=Navigate',start)
block=s[start:end]
assert '++t.routeFailures' in block and 'pkLegs.erase' in block
assert 'if(t.routeFailures>=5)fail("route_failed")' in block
assert 'route_no_legal_leg' in block
assert '40.f,20.f,10.f,5.f,2.f,1.f' in s
assert 'std::fabs(floor-tz)>3.f' in s
with tempfile.TemporaryDirectory() as d:
 out=Path(d)/'policy'
 subprocess.run(['c++','-std=c++14','-Wall','-Wextra','-Werror','-I'+str(root/'src/game/PlayerBots'),str(root/'tests/pk_route_progress_test.cpp'),'-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
print('PASS backoff never resets physical progress; bounded native-leg failures; short ground legs retained')
