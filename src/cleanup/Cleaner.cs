using System;
using System.IO;
using System.Linq;
using System.Diagnostics;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Globalization;

internal static partial class Cleaner {
 internal static string Normalize(string input){
  string s=input.Trim().Trim('"');
  Require(s.Length>0,"Use Browse to select Grid.exe.");
  s=Path.GetFullPath(s);
  if(String.Equals(Path.GetFileName(s),"Grid.exe",StringComparison.OrdinalIgnoreCase))s=Path.GetDirectoryName(s);
  Require(Directory.GetParent(s)!=null,"Choose the game folder.");
  return s.TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar);
 }
 static Plan Locate(string input,bool undo){
  string root=Normalize(input);
  for(var dir=new DirectoryInfo(root);dir!=null;dir=dir.Parent)Plain(dir.FullName);
  Require(File.Exists(Join(root,"Grid.exe"))&&Directory.Exists(Join(root,"tracks"))&&Directory.Exists(Join(root,"cars")),"Choose the Race Driver GRID folder with Grid.exe, tracks and cars.");
  foreach(string f in new[]{"Grid.exe","cars","tracks","d3d9.dll"})Plain(Join(root,f));
  string store=root+" - Mod archive";Plain(store);
  string live=Join(root,"d3d9.dll");
  int version=0;
  if(File.Exists(live)&&new FileInfo(live).Length<=4*1024*1024)Versions.TryGetValue(Digest(live),out version);
  Require(undo||version!=0,"Renderer not recognized. Select your Final 22 or supported GRID 17 to 21.1 folder. No files moved.");
  return new Plan{Root=root,Version=version,Store=store};
 }
 static void Closed(string root){
  foreach(var name in new[]{"Grid","GRIDLauncher","dlss5-feed-host64","GRID_Final_22","GRID_Hotfix_21_1"}){
   var procs=Process.GetProcessesByName(name);
   foreach(var p in procs)p.Dispose();
   Require(procs.Length==0,"Close "+name+" and retry.");
  }
  foreach(string f in new[]{"GRID17Bridge.ini.pending","GRIDLight10.pending","GRIDLight10.rollback"})
   Require(!Exists(Join(root,f)),"Finish the earlier installation or recovery first. Found "+f);
  foreach(var r in Rules.Values.Where(r=>r.Name.Contains(".preLight")&&r.Version>=130)){
   string basis=r.Name.Substring(0,r.Name.IndexOf(".preLight",StringComparison.Ordinal));
   string suffix=(r.Version/10).ToString();
   Require(!Exists(Join(root,basis+".new"+suffix))&&!Exists(Join(root,basis+".swap"+suffix)),"Unfinished Light installation found. No files moved.");
  }
 }
 internal static Plan Scan(string input){
  var p=Locate(input,false);
  foreach(var r in Rules.Values.OrderBy(r=>r.Name,StringComparer.OrdinalIgnoreCase)){
   if(r.Version>=p.Version)continue;
   try{
    var file=At(p.Root,r);
    if(!Exists(file))continue;
    p.Items.Add(ReadItem(p.Root,r));
   }catch(Exception e){p.Skipped.Add(r.Name+"   "+e.Message);}
  }
  return p;
 }
 const string Index="items.txt";
 static string Latest(Plan p){
  if(!Directory.Exists(p.Store))return null;
  return Directory.GetDirectories(p.Store,"Run-*").Where(s=>Regex.IsMatch(Path.GetFileName(s),@"^Run-\d{8}-\d{9}-[0-9a-f]{8}$"))
   .OrderByDescending(s=>s,StringComparer.Ordinal).FirstOrDefault();
 }
 static void WriteNew(string file,string data){
  var b=Text.GetBytes(data);
  using(var f=new FileStream(file,FileMode.CreateNew,FileAccess.Write,FileShare.None)){f.Write(b,0,b.Length);f.Flush(true);}
 }
 static void MarkDone(string batch,string state){
  string path=Join(batch,state);
  WriteNew(path,state);
 }
 static void CheckItem(string from,string to,Item i){
  var dst=At(to,i.Rule);
  Require(!Exists(dst),"Cannot overwrite "+dst);
  Require(ReadItem(from,i.Rule).Digest==i.Digest,"File changed. Scan again. "+i.Rule.Name);
 }
 static void Move(string from,string to,Item i){
  var src=At(from,i.Rule);var dst=At(to,i.Rule);
  if(i.Rule.IsDir)Directory.Move(src,dst);else File.Move(src,dst);
 }
 static void Transfer(string from,string to,List<Item> jobs){
  foreach(var i in jobs)CheckItem(from,to,i);
  var moved=new List<Item>();
  try{
   foreach(var i in jobs){
    string dst=At(to,i.Rule);
    Directory.CreateDirectory(Path.GetDirectoryName(dst));
    Move(from,to,i);
    moved.Add(i);
    Require(ReadItem(to,i.Rule).Digest==i.Digest,"Verification failed for "+i.Rule.Name);
   }
  }catch(Exception ex){
   bool partial=false;moved.Reverse();
   foreach(var j in moved){
    try{CheckItem(to,from,j);Move(to,from,j);}
    catch{partial=true;}
   }
   if(partial)throw new IOException("Partial move. Keep the archive and use Undo last cleanup. "+ex.Message);
   throw new IOException("Nothing left moved by this attempt. "+ex.Message);
  }
 }
 internal static string Apply(Plan preview,IEnumerable<string> choices){
  var p=Locate(preview.Root,false);Closed(p.Root);
  Require(preview.Version==p.Version,"Renderer changed. Scan again.");
  var names=new HashSet<string>(choices,StringComparer.Ordinal);
  var jobs=preview.Items.Where(i=>names.Contains(i.Rule.Name)).ToList();
  Require(jobs.Count>0&&names.Count==jobs.Count,"Select at least one recognized item.");
  var prior=Latest(p);
  if(prior!=null){
   Plain(prior);Require(File.Exists(Join(prior,"finished")),"Use Undo last cleanup to recover an interrupted run first.");
  }
  string path=Join(p.Store,"Run-"+DateTime.UtcNow.ToString("yyyyMMdd-HHmmssfff",CultureInfo.InvariantCulture)+"-"+Guid.NewGuid().ToString("N").Substring(0,8));
  string staging=path+".preparing";
  Require(!Exists(staging)&&!Exists(path),"Archive name collision. Retry.");
  foreach(var i in jobs){
   Require(i.Rule.Version<p.Version,"Active release protected.");
   CheckItem(p.Root,path,i);
  }
  Directory.CreateDirectory(staging);
  string data="GRID-CLEAN-1|"+TextHash(p.Root.ToUpperInvariant())+"|"+p.Version+"\n"+String.Join("\n",jobs.Select(i=>i.Digest+"|"+i.Rule.Name));
  WriteNew(Join(staging,Index),data);
  Directory.Move(staging,path);
  try{
   Closed(p.Root);
   Require(Locate(p.Root,false).Version==p.Version,"Renderer changed. Scan again.");
   Transfer(p.Root,path,jobs);
  }catch{
   if(jobs.All(i=>!Exists(Join(path,i.Rule.Name))))Directory.Move(path,path+".cancelled");
   throw;
  }
  MarkDone(path,"finished");
  return path;
 }
 internal static string Undo(string target){
  Plan p=Locate(target,true);Closed(p.Root);
  var path=Latest(p);
  Require(path!=null,"No pending cleanup to undo for this folder.");
  Plain(path);var record=Join(path,Index);Plain(record);
  Require(File.Exists(record)&&new FileInfo(record).Length<131072,"Incomplete archive index. Keep "+path);
  var rows=File.ReadAllLines(record,Text);
  Require(rows.Length>=2&&rows.Length<=Rules.Count+1,"Invalid archive index.");
  var head=rows[0].Split('|');int version=0;
  Require(head.Length==3&&head[0]=="GRID-CLEAN-1"&&head[1]==TextHash(p.Root.ToUpperInvariant())&&int.TryParse(head[2],out version)&&Versions.ContainsValue(version),"Archive belongs to a different installation.");
  var jobs=new List<Item>();var names=new HashSet<string>();
  foreach(var line in rows.Skip(1)){
   var cell=line.Split('|');Rule r=null;
   Require(cell.Length==2&&Regex.IsMatch(cell[0],"^[a-f0-9]{64}$")&&Rules.TryGetValue(cell[1],out r)&&names.Add(cell[1])&&r.Version<version,"Invalid archive entry.");
   if(!Exists(At(path,r))){
    Require(Exists(At(p.Root,r))&&ReadItem(p.Root,r).Digest==cell[0],"Missing archived file. "+r.Name);
    continue;
   }
   jobs.Add(new Item{Rule=r,Digest=cell[0]});
  }
  Transfer(path,p.Root,jobs);
  Directory.Move(path,path+".undone");
  return "Restored "+jobs.Count+" entries. The archive index was retained.";
 }
}
