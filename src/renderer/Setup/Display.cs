using System;
using System.Text;
using System.Xml;
using System.IO;
using System.Collections.Generic;
using System.Text.RegularExpressions;

public static partial class Final22 {
 static readonly Encoding Utf=new UTF8Encoding(false,true);
 const string Card="/hardware_settings_config[@version='39']/graphics_card/";
 static XmlDocument ReadXml(byte[] bytes) {
  var doc=new XmlDocument(); doc.XmlResolver=null;
  var settings=new XmlReaderSettings { DtdProcessing=DtdProcessing.Prohibit, XmlResolver=null };
  using(var reader=XmlReader.Create(new MemoryStream(bytes),settings)) doc.Load(reader);
  return doc;
 }
 static XmlElement Node(XmlDocument d,string name){
  string path=Card+(name=="gamma"||name=="multisampling"||name=="resolution" ? "" : "multisampling/")+name;
  var nodes=d.SelectNodes(path);
  Check(nodes.Count==1,"Expected GRID v39 display setting "+name+". No files were installed.");
  return (XmlElement)nodes[0];
 }
 // Only edit values GRID already stores. Preserve whitespace, comments, BOM and other settings.
 public static byte[] Display(byte[] b){
  Check(b!=null&&b.Length<=1048576,"Unexpected GRID display profile size.");
  var doc=ReadXml(b);
  var updates=new Dictionary<string,Dictionary<string,string>>();
  Action<string,string,string> set=(name,key,value)=>{
   var element=Node(doc,name);
   Check(element.HasAttribute(key),"Missing "+name+" attribute "+key+".");
   if(element.GetAttribute(key)==value)return;
   Check(doc.GetElementsByTagName(name).Count==1,"Ambiguous display field "+name+".");
   if(!updates.ContainsKey(name))updates[name]=new Dictionary<string,string>();
   updates[name][key]=value;
   element.SetAttribute(key,value);
  };
  string gamma=Node(doc,"gamma").GetAttribute("level");
  if(!Regex.IsMatch(gamma,@"^0\.90*$"))set("gamma","level","0.9");
  var res=Node(doc,"resolution");
  if(res.GetAttribute("width")!="1920"||res.GetAttribute("height")!="1080"){
   set("resolution","width","1920");set("resolution","height","1080");
   if(res.HasAttribute("oldWidth"))set("resolution","oldWidth","1920");
   if(res.HasAttribute("oldHeight"))set("resolution","oldHeight","1080");
  }
  set("multisampling","option","8xmsaa");
  set("back_buffer","level","8xmsaa");set("colour_target","level","8xmsaa");
  // Use GRID's full option layout when switching AA. Leave working 8x layouts alone.
  if(updates.ContainsKey("multisampling")||updates.ContainsKey("back_buffer")||updates.ContainsKey("colour_target")){
   foreach(var name in new[]{"minimap","dynamic_envmap","static_envmap","rear_view_mirror"})
    if(doc.SelectSingleNode(Card+"multisampling/"+name)!=null)set(name,"level",name=="minimap"?"4xmsaa":"0");
  }
  if(updates.Count==0)return b;
  string orig=Utf.GetString(b);
  string changed=Regex.Replace(orig,@"<!--[\s\S]*?-->|<!\[CDATA\[[\s\S]*?\]\]>|<([a-zA-Z0-9_]+)\s+[^<>]*>",m=>{
   Dictionary<string,string> attrs;
   if(!updates.TryGetValue(m.Groups[1].Value,out attrs))return m.Value;
   return Regex.Replace(m.Value,@"(\s)(\w+)(\s*=\s*)([""'])(.*?)\4",a=>{
    string v;
    if(!attrs.TryGetValue(a.Groups[2].Value,out v))return a.Value;
    return a.Groups[1].Value+a.Groups[2].Value+a.Groups[3].Value+a.Groups[4].Value+v+a.Groups[4].Value;
   });
  });
  byte[] result=Utf.GetBytes(changed);
  Check(ReadXml(result).OuterXml==doc.OuterXml,"Unexpected display format. Stopped before applying any changes.");
  return result;
 }
}
