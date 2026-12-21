using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Security.Cryptography;
using System.Diagnostics;
using System.Collections.Generic;
using System.Text.RegularExpressions;
public static partial class Final22{
 public static void Check(bool yes,string why){if(!yes)throw new InvalidDataException(why);}
 public static string Hash(byte[] b){using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(b)).Replace("-","").ToLowerInvariant();}
 static string J(string a,string b){return Path.Combine(a,b.Replace('/',Path.DirectorySeparatorChar));}
 const string GameProfile="hardwaresettings/hardware_settings_config.xml", UserProfile="@Documents", Backup="GRIDFinal22_Backup";
 static StringBuilder notes=new StringBuilder();
 static void Log(string s){Console.WriteLine(s);notes.AppendLine(s);}
 static bool Exists(string f){return File.Exists(f)||Directory.Exists(f);}
 static void Plain(string f){if(Exists(f))Check((File.GetAttributes(f)&FileAttributes.ReparsePoint)==0,"Linked item left alone. "+f);}
 static byte[] Read(string path){
  Plain(path);Check(new FileInfo(path).Length<=96L*1024*1024,"File above size budget. "+path);return File.ReadAllBytes(path);
 }
 static string Digest(string path){return File.Exists(path)?Hash(Read(path)):"-";}
 static void Fresh(string p,byte[] bytes){using(var f=new FileStream(p,FileMode.CreateNew,FileAccess.Write,FileShare.None)){f.Write(bytes,0,bytes.Length);f.Flush(true);}}
 static void GameCheck(string root){
  Check(File.Exists(J(root,"Grid.exe"))&&Directory.Exists(J(root,"cars"))&&Directory.Exists(J(root,"tracks")),"Select the Race Driver GRID folder containing Grid.exe, cars and tracks.");
  Plain(root);Plain(J(root,Backup));Check(!Exists(J(root,"GRID17Bridge.ini.pending")),"Finish Feeder recovery first.");
  foreach(var name in new[]{"Grid","GRIDLauncher","dlss5-feed-host64"}){
   var processes=Process.GetProcessesByName(name);foreach(var p in processes)p.Dispose();Check(processes.Length==0,"Close "+name+" before changes.");
  }
 }
 static void Atomic(string dest,byte[] bytes){
  var temp=dest+".final22-"+Guid.NewGuid().ToString("N");
  try{
   Fresh(temp,bytes);
   if(File.Exists(dest))File.Replace(temp,dest,null);else File.Move(temp,dest);
   Check(Digest(dest)==Hash(bytes),"File verification failed. "+dest);
  }finally{if(File.Exists(temp))File.Delete(temp);}
 }
 class Job{
  public string key,path,before,after,backup,staged;
 }
 class Group{
  public string root,doc,dir,group;public List<Job> jobs=new List<Job>();
  public Group(string folder,string docs,string type){
   Check(Regex.IsMatch(type,@"^Install-[0-9]{6}$"),"Unknown backup folder.");
   root=folder;group=type;dir=J(root,Backup+"/"+type);Plain(dir);
   doc=String.IsNullOrWhiteSpace(docs)?null:J(docs,"Codemasters/GRID/"+GameProfile);
  }
  public string Resolve(string key){
   if(key==UserProfile){Check(doc!=null,"Documents folder unavailable.");
    for(string pDoc=Path.GetDirectoryName(doc);pDoc!=null;pDoc=Path.GetDirectoryName(pDoc)){
     Plain(pDoc);
     if(Path.GetFileName(pDoc).Equals("Codemasters",StringComparison.OrdinalIgnoreCase))break;
    }
    Plain(doc);return doc;}
   bool ok=key=="d3d9.dll"||key==GameProfile;
   Check(ok,"Unexpected backup path.");string p=root;foreach(string name in key.Split('/')){p=J(p,name);Plain(p);}return p;
  }
  public void Add(string key,Func<byte[],byte[]> fn,bool required=true,bool allowNew=false){
   string path=Resolve(key);
   if(!File.Exists(path)&&!allowNew){if(required)throw new IOException("Missing "+path);Log("Skipped missing "+key);return;}
   byte[] original=File.Exists(path)?Read(path):null;
   byte[] after=fn(original);
   if(after==null){Log("Skipped unsupported "+key);return;}
   string a=original==null?"-":Hash(original),b=Hash(after);
   if(a==b){Log("Already set   "+key);return;}
   int i=jobs.Count;
   string back=J(dir,i+".original"),stage=J(dir,i+".new");
   if(original!=null){Fresh(back,original);Check(Digest(back)==a,"Backup failed.");}
   Fresh(stage,after);Check(Digest(stage)==b,"Stage failed.");
   jobs.Add(new Job{key=key,path=path,before=a,after=b,backup=back,staged=stage});
   Log("Prepared   "+key);
  }
  public void Commit(){
   if(jobs.Count==0){Log("No changes for "+group);Directory.Delete(dir,false);return;}
   Fresh(J(dir,"index.txt"),Utf.GetBytes(String.Join("\n",jobs.Select(j=>j.key+"|"+j.before+"|"+j.after))));
   try{
    foreach(var j in jobs){
     Check(Digest(j.path)==j.before,"Changed during install. "+j.key);
     byte[] next=Read(j.staged);Check(Hash(next)==j.after,"Staged data changed.");
     Atomic(j.path,next);
    }
    Fresh(J(dir,"complete"),Utf.GetBytes("verified"));
   }catch{Log("Commit interrupted. Restoring originals.");Revert();throw;}
   foreach(var j in jobs)if(File.Exists(j.staged))File.Delete(j.staged);
   Log(group+" installed. Verified "+jobs.Count+" changed files.");
  }
  public void ArchiveGroup(){
   string done=dir+".saved-"+DateTime.UtcNow.ToString("yyyyMMdd-HHmmss")+"-"+Guid.NewGuid().ToString("N").Substring(0,6);
   Directory.Move(dir,done);
  }
  public void Load(){
   foreach(string line in Utf.GetString(Read(J(dir,"index.txt"))).Split('\n')){
    string[] row=line.Split('|');
    Check(row.Length==3&&Regex.IsMatch(row[1],"^(-|[a-f0-9]{64})$")&&Regex.IsMatch(row[2],"^[a-f0-9]{64}$"),"Damaged backup record.");
    Check(row[1]!="-"||row[0]=="d3d9.dll","Unexpected file creation.");
    Check(!jobs.Any(k=>k.key==row[0]),"Repeated backup entry.");
    if(row[0]=="d3d9.dll")Check(row[2]==New,"This renderer backup belongs to a different build.");
    jobs.Add(new Job{key=row[0],path=Resolve(row[0]),before=row[1],after=row[2],backup=J(dir,jobs.Count+".original")});
   }
  }
  public void Revert(){
   foreach(var j in jobs){
    if(Digest(j.path)==j.after && j.before!="-")
     Check(Digest(j.backup)==j.before,"Backup checksum mismatch. "+j.key);
   }
   bool complete=true;
   foreach(var j in jobs.AsEnumerable().Reverse()){
    string now=Digest(j.path);
    if(now==j.before)continue;
    if(now!=j.after){Log("Preserved later change   "+j.key);complete=false;continue;}
    if(j.before=="-")File.Delete(j.path);
    else{
     byte[] original=Read(j.backup);Check(Hash(original)==j.before,"Backup checksum mismatch. "+j.key);
     Atomic(j.path,original);
    }
    Check(Digest(j.path)==j.before,"Restore failed. "+j.key);
   }
   ArchiveGroup();
   if(complete)Log("Restored "+group+". Original backups retained.");
   else Log("Restored matching files only. Later edits and previous backups were kept.");
  }
 }
}
