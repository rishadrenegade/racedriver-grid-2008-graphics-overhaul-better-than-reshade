using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text.RegularExpressions;
using System.Collections.Generic;

public static partial class Final22 {
 static readonly string[] Known={
  "0734fb98d6efd8fb16ede0710b0cc20ebd70f63f4a2adcbd59b77d4255eb789c", // 21.1
  "c370650a1393d87c0a1f4fa7334bacac7d1d1dd637311457a6bb05e80b06c4f6", // 21
  "ce024f875f0cf5fdbacf5f2392a15ad9faf71cbf372ca2b0a0baa50bb0c8c39e", // 20
  "f7961421998bea9a41eae9d34c520f23118c3986f467eb5539e5b7a370134442", // 19
  "67494ee1680b060c2f0a140a0093ff01ec233d81b5ade2000cc7a21739913c31", // 18
  "f30ed0068e8a1982f7212d9b6b580dddad3872c925df713a1466c37eaf193585"  // 17
 };
 static byte[] Payload(){
  using(var data=Assembly.GetExecutingAssembly().GetManifestResourceStream("GRID22.Renderer"))
  using(var bytes=new MemoryStream()){
   Check(data!=null,"Missing renderer. Extract a fresh installer.");
   data.CopyTo(bytes);byte[] dll=bytes.ToArray();
   Check(Hash(dll)==New,"Renderer checksum mismatch. Extract a fresh installer.");
   return dll;
  }
 }
 static int Latest(string root){
  string dir=J(root,Backup);
  if(!Directory.Exists(dir))return 0;
  return Directory.EnumerateDirectories(dir,"Install-*").Select(p=>Path.GetFileName(p))
   .Where(s=>Regex.IsMatch(s,@"^Install-[0-9]{6}$")).Select(s=>Int32.Parse(s.Substring(8))).DefaultIfEmpty(0).Max();
 }
 static string ID(int n){return "Install-"+n.ToString("D6");}
 static IEnumerable<string> Profiles(Group g){
  if(g.doc!=null && File.Exists(g.Resolve(UserProfile)))yield return UserProfile;
  if(File.Exists(g.Resolve(GameProfile)))yield return GameProfile;
 }
 static bool Inspect(Group g){
  bool ok=Digest(g.Resolve("d3d9.dll"))==New;
  Log(ok?"Locked renderer verified.":"Final 22 renderer missing or different.");
  int n=0;
  foreach(var key in Profiles(g)){
   byte[] bytes=Read(g.Resolve(key));
   bool ready=Hash(bytes)==Hash(Display(bytes));
   Log((key==UserProfile?"Documents":"Game folder")+(ready?" matches the preset.":" needs a display update."));
   n++;ok&=ready;
  }
  Check(n>0,"No GRID display profile found. Start GRID once, save your graphics settings, close it and try again.");
  if(ok)Log("1920 x 1080   /   8x MSAA   /   Gamma 0.9");
  return ok;
 }
 static void Apply(string root,string docs,int previous){
  var dll=Payload();
  if(previous>0){
   var prior=new Group(root,docs,ID(previous));
   Check(File.Exists(J(prior.dir,"complete"))&&File.Exists(J(prior.dir,"index.txt")),"An earlier install was interrupted. Choose Restore first.");
  }
  var g=new Group(root,docs,ID(previous+1));
  var before=Digest(g.Resolve("d3d9.dll"));
  Check(before=="-"||before==New||Known.Contains(before),"Unrecognized d3d9.dll. It was left in place. Select a clean GRID folder or the working 21.1 installation.");
  var keys=Profiles(g).ToArray();
  Check(keys.Length>0,"No GRID display profile found. Start GRID once, save your graphics settings, close it and try again.");
  var profiles=keys.ToDictionary(k=>k,k=>Read(g.Resolve(k)));
  var next=profiles.ToDictionary(kv=>kv.Key,kv=>Display(kv.Value));
  if(before==New && keys.All(k=>Hash(profiles[k])==Hash(next[k]))){
   Inspect(g);Log("Already installed. Your backups are unchanged.");return;
  }
  Check(!Exists(g.dir),"Backup folder already exists.");
  Directory.CreateDirectory(g.dir);
  try{
   g.Add("d3d9.dll",old=>{Check((old==null?"-":Hash(old))==before,"Renderer changed during setup.");return dll;},true,true);
   foreach(var key in keys)g.Add(key,old=>{Check(Hash(old)==Hash(profiles[key]),"Display profile changed during setup.");return next[key];});
   GameCheck(root);
   g.Commit();
  }catch{
   if(Directory.Exists(g.dir)&&!File.Exists(J(g.dir,"index.txt")))g.ArchiveGroup();
   throw;
  }
  Check(Inspect(g),"Verification failed. Close GRID and choose Restore.");
  Log("Backup saved in "+Backup+Path.DirectorySeparatorChar+g.group);
 }
 static void Undo(string root,string docs,int previous){
  if(previous==0){Log("No active Final 22 backup found in this folder.");return;}
  var g=new Group(root,docs,ID(previous));
  if(!File.Exists(J(g.dir,"index.txt"))){
   Check(!File.Exists(J(g.dir,"complete")),"Missing backup index. Original copies kept.");
   g.ArchiveGroup(); Log("Archived an interrupted preparation.");return;
  }
  g.Load();Check(g.jobs.Count!=0,"Empty backup index.");g.Revert();
  if(previous>1)Log("An earlier installation is still available to restore.");
 }
 public static string Normalize(string target){
  target=target.Trim().Trim('"');
  Check(target.Length>0,"Use Browse to select Grid.exe.");
  string root=Path.GetFullPath(target);
  if(String.Equals(Path.GetFileName(root),"Grid.exe",StringComparison.OrdinalIgnoreCase))root=Path.GetDirectoryName(root);
  if(root.Length>Path.GetPathRoot(root).Length)root=root.TrimEnd(Path.DirectorySeparatorChar,Path.AltDirectorySeparatorChar);
  return root;
 }
 public static string Run(string action,string target,string docs){
  notes.Length=0;
  string root=Normalize(target);
  GameCheck(root);
  int previous=Latest(root);
  if(action=="apply")Apply(root,docs,previous);
  else if(action=="restore")Undo(root,docs,previous);
  else if(action=="verify"){
   Payload();
   if(!Inspect(new Group(root,docs,ID(previous+1))))Log("Use Install to apply the locked preset.");
   if(previous>0)Log("Last backup   "+ID(previous));
  }else throw new ArgumentException("Unknown action.");
  return notes.ToString().TrimEnd();
 }
}
