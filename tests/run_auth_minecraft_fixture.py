"""Synthetic local HTTPS only. All token strings deliberately fictitious."""
import json,subprocess,sys,tempfile,base64,datetime
from pathlib import Path
from urllib.parse import parse_qs
from run_auth_https_fixture import certificate,serve
from run_auth_oauth_fixture import OAuthFixture,CLIENT,DEVICE,GRANT
class Fixture(OAuthFixture):
    seen=[];starts=0;polls=0;refresh=0;cert_payload=None
    def reply(self,step,data):
        type(self).seen.append(step);self.payload(200,data)
    def do_POST(self):
        n=int(self.headers.get('Content-Length','0'));kind=int(self.path.rsplit('/',1)[1]);cls=type(self);assert (0<=n<4096 if kind==9 else 0<n<4096)
        data=self.rfile.read(n).decode('ascii')
        stage=cls.refresh
        if kind==0:
            assert parse_qs(data)=={'client_id':[CLIENT],'scope':['XboxLive.signin offline_access']}
            cls.starts+=1
            if cls.starts==1:self.payload(401,{'error':'invalid_client','error_codes':[700016],'error_description':'Not exposed: synthetic arbitrary description'});return
            if cls.starts==2:self.payload(401,{'error':'invalid_client','error_codes':['700016',12345678,1234]});return
            if cls.starts==3:self.payload(200,{'device_code':DEVICE,'user_code':'TEST-123','verification_uri':'https://www.microsoft.com/link?next=ignored','expires_in':900,'interval':5});return
            self.reply('device',{'device_code':('A'*1045),'user_code':'TEST1234','verification_uri':'https://www.microsoft.com/link','expires_in':900,'interval':5,'message':'synthetic message ignored'});return
        if kind==1:
            assert parse_qs(data)=={'client_id':[CLIENT],'grant_type':[GRANT],'device_code':['A'*1045]};cls.seen.append('poll');cls.polls+=1
            if cls.polls<3:self.payload(400,{'error':'authorization_pending' if cls.polls==1 else 'slow_down'});return
            self.payload(200,{'token_type':'Bearer','scope':'XboxLive.signin','access_token':'synthetic-ms-0','refresh_token':'synthetic-refresh-0','expires_in':60});return
        if kind==7:
            assert parse_qs(data)=={'client_id':[CLIENT],'grant_type':['refresh_token'],'refresh_token':['synthetic-refresh-0'],'scope':['XboxLive.signin offline_access']};cls.refresh+=1
            self.reply('refresh',{'token_type':'Bearer','scope':'XboxLive.signin','access_token':'synthetic-ms-1','refresh_token':'synthetic-refresh-1','expires_in':60});return
        if kind==9:
            assert not data and self.headers['Authorization']==f'Bearer synthetic-game-{stage}'
            if stage==0:
                self.reply('certificate',cls.cert_payload)
            else:
                # The JSON/PEM spelling must not affect the certificate payload.
                cls.seen.append('certificate')
                data=json.dumps(cls.offset_payload).replace('=',r'\u003d').replace('/',r'\/')
                body=data.encode('ascii')
                self.send_response(200)
                self.send_header('Content-Type','application/json')
                self.send_header('Content-Length',str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            return
        data=json.loads(data)
        claims={'DisplayClaims':{'xui':[{'uhs':'123456'}]},'NotAfter':'2099-01-01T00:00:00Z'}
        if kind==2:
            assert self.headers['x-xbl-contract-version']=='1' and data=={'RelyingParty':'http://auth.xboxlive.com','TokenType':'JWT','Properties':{'AuthMethod':'RPS','SiteName':'user.auth.xboxlive.com','RpsTicket':f'd=synthetic-ms-{stage}'}}
            self.reply('xbox_user',dict(claims,Token=f'synthetic-user-{stage}'));return
        if kind==3:
            assert self.headers['x-xbl-contract-version']=='1' and data=={'Properties':{'SandboxId':'RETAIL','UserTokens':[f'synthetic-user-{stage}']},'RelyingParty':'rp://api.minecraftservices.com/','TokenType':'JWT'}
            self.reply('xsts',dict(claims,Token=f'synthetic-xsts-{stage}'));return
        if kind==4:
            assert data=={'identityToken':f'XBL3.0 x=123456;synthetic-xsts-{stage}'}
            self.reply('minecraft',{'access_token':f'synthetic-game-{stage}','token_type':'Bearer','expires_in':60,'roles':['fixture']});return
        if kind==8:
            assert data=={'accessToken':f'synthetic-game-{stage}','selectedProfile':'123456781234123412341234567890ab','serverId':'0123456789ABCDEFGHIJKLMNOPQRSTUV01234567'}
            cls.seen.append('join');self.send_response(204);self.send_header('Content-Length','0');self.end_headers();return
        raise AssertionError('unexpected synthetic stage')
    def do_GET(self):
        kind=int(self.path.rsplit('/',1)[1]);assert self.headers['Authorization']==f'Bearer synthetic-game-{type(self).refresh}'
        if kind==5:self.reply('ownership',{'items':[{'name':'game_minecraft','signature':'fixture'},{'name':'product_minecraft'}]});return
        if kind==6:self.reply('profile',{'id':'123456781234123412341234567890ab','name':'NeutralFixture','skins':[],'capes':[]});return
        raise AssertionError('unexpected synthetic GET')
with tempfile.TemporaryDirectory(prefix='voxellink-mc-auth-fixture-') as td:
    cert,key=certificate(Path(td),'good','localhost');wrong,_=certificate(Path(td),'wrong','other.invalid')
    # Synthetic key pair only; never log/read a real account key. Entire temp directory removed.
    private=Path(td)/'fixture-private.pem';public=Path(td)/'fixture-public.pem'
    subprocess.run(['openssl','genpkey','-algorithm','RSA','-pkeyopt','rsa_keygen_bits:2048','-out',str(private)],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
    subprocess.run(['openssl','pkey','-in',str(private),'-pubout','-out',str(public)],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
    now=datetime.datetime.now(datetime.timezone.utc)
    Fixture.cert_payload={'keyPair':{'privateKey':private.read_text(),'publicKey':public.read_text()},'publicKeySignatureV2':base64.b64encode(bytes([7])*256).decode(),'expiresAt':(now+datetime.timedelta(days=2)).isoformat().replace('+00:00','Z'),'refreshedAfter':(now+datetime.timedelta(days=1)).isoformat().replace('+00:00','Z')}

    offset=datetime.timezone(datetime.timedelta(hours=-4))
    Fixture.offset_payload=dict(Fixture.cert_payload,
        keyPair={k: v.replace('PRIVATE KEY','RSA PRIVATE KEY').replace('PUBLIC KEY','RSA PUBLIC KEY')
                 for k,v in Fixture.cert_payload['keyPair'].items()},
        expiresAt=(now+datetime.timedelta(days=2)).astimezone(offset).isoformat(),
        refreshedAfter=(now+datetime.timedelta(days=1)).isoformat())

    with serve(cert,key,Fixture) as port:subprocess.run([sys.argv[1],cert,port,wrong],check=True,timeout=60)
    class Deny(Fixture):
        seen=[];starts=3;polls=0;refresh=0;failure="game"
        def do_POST(self):
            kind=int(self.path.rsplit('/',1)[1])
            if (kind==3 and self.failure.startswith("xsts")) or (kind==4 and self.failure in ("game","registration","registration_full","registration_problem","registration_malicious","html","bad_json","html_success")):
                n=int(self.headers.get("Content-Length","0"));self.rfile.read(n)
                type(self).seen.append("denied")
                if kind==3:self.payload(401,{"XErr":0x8015dc05 if self.failure=="xsts" else 0xffffffff+1,"Identity":"DO NOT SHOW", "Message":"DO NOT SHOW"})
                elif self.failure=="registration":self.payload(403,{"error":"Forbidden","errorMessage":"iNVALID APP REGISTRATION"})
                elif self.failure=="registration_full":self.payload(403,{"error":"Forbidden","errorMessage":"Invalid app registration, see https://aka.ms/AppRegInfo for more information"})
                elif self.failure in ("html","bad_json","html_success"):
                    data=b"<html>Denied</html>" if self.failure!="bad_json" else b"{invalid"
                    self.send_response(200 if self.failure=="html_success" else 403)
                    self.send_header("Content-Type","application/json" if self.failure=="bad_json" else "text/html")
                    self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
                elif self.failure=="registration_problem":
                    data=json.dumps({"errorMessage":"Invalid app registration, see https://aka.ms/AppRegInfo for more information"}).encode("ascii")
                    self.send_response(403);self.send_header("Content-Type","application/problem+json");self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
                elif self.failure=="registration_malicious":self.payload(403,{"errorType":"Invalid app registration; private@example.invalid","error":"DO NOT SHOW"})
                else:self.payload(403,{"error":"Forbidden","errorMessage":"DO NOT SHOW"})
                return
            super().do_POST()
    for failure in ("game","registration","registration_full","registration_problem","registration_malicious","html","bad_json","html_success","xsts","xsts_unknown"):
        Deny.seen=[];Deny.starts=3;Deny.polls=0;Deny.refresh=0;Deny.failure=failure
        with serve(cert,key,Deny) as port:subprocess.run([sys.argv[1],cert,port,wrong,failure],check=True,timeout=30)
        assert Deny.seen==["device","poll","poll","poll","xbox_user"]+(["xsts"] if not failure.startswith("xsts") else [])+["denied"]

expect=['device','poll','poll','poll','xbox_user','xsts','minecraft','ownership','profile','certificate','join','refresh','xbox_user','xsts','minecraft','ownership','profile','certificate','join']
assert Fixture.seen==expect
print('Exact synthetic HTTPS request chain, rotated refresh and no unapproved network PASS')
