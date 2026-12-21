using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Linq;
using System.Collections.Generic;
using System.Security.Cryptography;

internal static partial class Cleaner {
 internal sealed class Rule {
  public string Name,Kind,Hash;
  public int Version;
  public bool IsDir {get{return Kind=="FolderKit"||Kind=="Backup";}}
 }
 internal sealed class Item {
  public Rule Rule;
  public string Digest;
  public long Bytes;
  public int Files;
  public string Label {get{
   switch(Rule.Kind){
    case "Kit":case "FolderKit":return "Old installer";
    case "Config":return "Old settings";
    case "Log":return "Old log";
    case "Backup":return "Backup folder";
    default:return "Backup file";
   }
  }}
 }
 internal sealed class Plan {
  public string Root, Store;
  public int Version;
  public readonly List<Item> Items=new List<Item>();
  public readonly List<string> Skipped=new List<string>();
  public string Release {get{return Version==211?"21.1":(Version/10).ToString();}}
 }
 static readonly Dictionary<string,Rule> Rules=new Dictionary<string,Rule>(StringComparer.Ordinal);
 static readonly Dictionary<string,int> Versions=new Dictionary<string,int>();
 static void Add(string name,int version,string kind,string hash=""){
  Rules.Add(name,new Rule{Name=name,Kind=kind,Version=version,Hash=hash});
 }
 const string Profile="hardwaresettings/hardware_settings_config.xml";
 static Cleaner(){
  AddKnown();
  foreach(var n in "09 10 101 102 11 111 112 113 114 115 116 117 12 121 13 14 15 16".Split(' ')){
   int v=int.Parse(n)*(n.Length==2?10:1);
   Add("GRIDLight"+n+".log",v,"Log");
   if(v>=130)Add("GRIDLight"+n+"-compiler.log",v,"Log");
  }
  Add("GRIDLight.ini",121,"Config");
  Add("GRIDExposure115.ini",121,"Config");
  Add(Profile+".pre114",114,"Archive");
  Add(Profile+".preLight12",120,"Archive");
  Add("database/database.bin.preLight12",120,"Archive");
  foreach(string f in new[]{Profile,"cars/carlodsettings.xml","tracks/ornament_mip_streaming.xml"})
   Add(f+".preLOD121",121,"Archive");
  for(int i=13;i<=17;i++){
   string ini="GRIDOptics"+i+".ini";
   // Versions 17 through 21.1 read this INI. Only 22 has baked optics.
   Add(ini,i==17?211:i*10,"Config");
   var sources=new List<string>{"d3d9.dll",ini};
   if(i<=15)sources.AddRange(new[]{"effects/tunePfx.xml","effects/particleMaterials.xml",Profile});
   foreach(string f in sources)
    foreach(string suffix in new[]{".preLight",".applied",".absent"})Add(f+suffix+i,i*10,"Archive");
  }
  Add("GRIDNative18_Backup",180,"Backup");
  Add("GRIDSun19_Backup",190,"Backup");
  Add("GRIDFocus20_Backup",200,"Backup");
  Add("GRIDFinal21_Backup",210,"Backup");
  Add("GRIDHotfix211_Backup",211,"Backup");
 }
 static void Require(bool ok,string why){if(!ok)throw new InvalidDataException(why);}
 static string Join(string root,string path){return Path.Combine(root,path.Replace('/',Path.DirectorySeparatorChar));}
 static bool Exists(string path){return Directory.Exists(path)||File.Exists(path);}
 static void Plain(string path){
  FileAttributes a;
  try{a=File.GetAttributes(path);}
  catch(FileNotFoundException){return;}catch(DirectoryNotFoundException){return;}
  Require((a&FileAttributes.ReparsePoint)==0,"Linked path left in place. "+path);
 }
 // All input paths are reconstructed from exact catalog keys.
 static string At(string dir,Rule r){
  Plain(dir);
  foreach(var part in r.Name.Split('/')){dir=Join(dir,part);Plain(dir);}
  return dir;
 }
 static readonly Encoding Text=new UTF8Encoding(false,true);
 static string Digest(Stream input){
  using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(input)).Replace("-","").ToLowerInvariant();
 }
 static string Digest(string file){
  Plain(file);using(var s=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.Read))return Digest(s);
 }
 static string TextHash(string s){using(var b=new MemoryStream(Text.GetBytes(s)))return Digest(b);}
 static void Walk(string dir,string rel,Item item,List<string> hashes,int depth){
  Require(depth<10&&hashes.Count<8192,"Unrecognized directory structure.");
  foreach(var path in Directory.GetFileSystemEntries(dir)){
   Plain(path);
   string key=rel+Path.GetFileName(path);
   if(Directory.Exists(path)){
    if(item.Rule.Kind=="Backup")Require(depth==0&&Regex.IsMatch(key,@"^(Core|Display|Night|Sky|Detroit|DetroitExtra)(\.saved-\d{8}-\d{6}-[0-9a-f]{6})?$"),"Unknown backup group.");
    Walk(path,key+"/",item,hashes,depth+1);
   }else{
    if(item.Rule.Kind=="Backup"){
     bool allow=depth==1 && Regex.IsMatch(Path.GetFileName(path),@"^(complete|index\.txt|\d+\.original|parked-lamp\.pssg)$");
     if(item.Rule.Version==190)allow=key=="Native18.dll";
     if(item.Rule.Version==200)allow=key=="Sun19.dll"||Regex.IsMatch(key,@"^(game|user)-v39\.xml(\.sha256)?$");
     Require(allow,"Unexpected file in backup directory.");
    }
    Require(key.IndexOfAny(new[]{'|','\n','\r'})<0,"Invalid filename.");
    item.Bytes+=new FileInfo(path).Length;item.Files++;
    Require(item.Files<=8192&&item.Bytes<=4L*1024*1024*1024,"Unexpectedly large folder.");
    hashes.Add(key.ToUpperInvariant()+"|"+Digest(path)+"\n");
   }
  }
 }
 static Item ReadItem(string dir,Rule rule){
  var item=new Item{Rule=rule};
  string path=At(dir,rule);
  if(rule.IsDir){
   Require(Directory.Exists(path),"Expected folder missing. "+rule.Name);
   var rows=new List<string>();Walk(path,"",item,rows,0);
   if(rule.Kind=="Backup"){
    if(rule.Version==190||rule.Version==200){
     int v;var dll=Join(path,rule.Version==190?"Native18.dll":"Sun19.dll");
     Require(File.Exists(dll)&&Versions.TryGetValue(Digest(dll),out v)&&v==rule.Version-10,"Unknown archived DLL.");
    }else{
     Require(Directory.GetDirectories(path).Length>0,"Empty backup.");
     foreach(var child in Directory.GetDirectories(path)){
      var index=Join(child,"index.txt");
      if(!File.Exists(index)&&Path.GetFileName(child).Contains(".saved-")&&Directory.GetFileSystemEntries(child).Length==0)continue;
      Require(File.Exists(index)&&new FileInfo(index).Length<1024*1024,"Unrecognized backup.");
      if(!Path.GetFileName(child).Contains(".saved-"))Require(File.Exists(Join(child,"complete")),"Unfinished restore data.");
      var records=File.ReadAllLines(index,Text);
      Require(records.Length>0&&records.All(line=>Regex.IsMatch(line,@"^[^|]+\|(-|[a-f0-9]{64})\|(-|[a-f0-9]{64})$")),"Unknown backup format.");
     }
    }
   }
   rows.Sort(StringComparer.Ordinal);item.Digest=TextHash(String.Concat(rows));
  }else{
   Require(File.Exists(path),"File missing. "+rule.Name);
   item.Bytes=new FileInfo(path).Length;item.Files=1;
   Require(item.Bytes<=96L*1024*1024,"Unexpected file size.");
   if(rule.Kind=="Config"){
    Require(item.Bytes<=262144,"Unknown INI.");
    string content=File.ReadAllText(path);
    string section=rule.Name=="GRIDExposure115.ini"?"[Exposure]":"[GRIDLight]";
    Require(content.IndexOf(section,StringComparison.OrdinalIgnoreCase)>=0,"Unknown INI.");
   }
   item.Digest=Digest(path);
  }
  Require(rule.Hash==""||rule.Hash==item.Digest,"Unrecognized installer.");
  return item;
 }
}
