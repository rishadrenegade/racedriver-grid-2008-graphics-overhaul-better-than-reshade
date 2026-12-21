using System;
using System.Drawing;
using System.Windows.Forms;
using System.Linq;
using System.IO;
using System.Threading;
using System.Reflection;
using System.ComponentModel;

[assembly:AssemblyTitle("GRID Mod Cleanup")]
[assembly:AssemblyDescription("Local cleanup and restore for Race Driver GRID (2008)")]
[assembly:AssemblyVersion("1.0.0.0")]

sealed class CleanupWindow:Form{
 static readonly Color Ink=Color.FromArgb(19,25,34),Soft=Color.FromArgb(192,205,219),Gold=Color.FromArgb(255,208,72),Slate=Color.FromArgb(46,59,76);
 readonly TextBox folder=new TextBox();
 readonly ListView list=new ListView();
 readonly Label summary=new Label(),details=new Label();
 readonly Button browse=new Button(),scan=new Button(),undo=new Button(),clean=new Button(),kept=new Button();
 Cleaner.Plan preview;
 bool busy;
 void Caption(Label l,string s,int x,int y,int w,int h,float size,Color col,bool bold){
  l.Text=s;l.SetBounds(x,y,w,h);l.Font=new Font("Segoe UI",size,bold?FontStyle.Bold:FontStyle.Regular);
  l.ForeColor=col;l.UseMnemonic=false;Controls.Add(l);
 }
 void ButtonAt(Button b,string s,int x,int y,int w,bool main,Action run){
  b.Text=s;b.SetBounds(x,y,w,36);b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;
  b.BackColor=main?Gold:Slate;b.ForeColor=main?Ink:Color.White;b.Font=new Font("Segoe UI",10,FontStyle.Bold);
  b.Cursor=Cursors.Hand;b.Click+=delegate{run();};Controls.Add(b);
 }
 static string Find(string[] args){
  if(args.Length>0)return args[0];
  string here=AppDomain.CurrentDomain.BaseDirectory;
  foreach(var root in new[]{here,Path.Combine(here,".."),Environment.CurrentDirectory,
   @"D:\Grid Graphics overhaul pack\Race Driver - GRID",Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),@"Steam\steamapps\common\Grid"),@"D:\SteamLibrary\steamapps\common\Grid"}){
   if(File.Exists(Path.Combine(root,"Grid.exe"))&&Directory.Exists(Path.Combine(root,"cars")))return Cleaner.Normalize(root);
  }
  return "";
 }
 static string SizeOf(long bytes){
  if(bytes<1024)return bytes+" B";
  if(bytes<1048576)return (bytes/1024.0).ToString("0.#")+" KB";
  return (bytes/1048576.0).ToString("0.##")+" MB";
 }
 public CleanupWindow(string[] args){
  AutoScaleDimensions=new SizeF(96F,96F);AutoScaleMode=AutoScaleMode.Dpi;
  Font=new Font("Segoe UI",10);ClientSize=new Size(790,577);Text="GRID   /   Mod cleanup";
  BackColor=Ink;ForeColor=Color.White;ShowIcon=false;FormBorderStyle=FormBorderStyle.FixedSingle;
  MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
  Caption(new Label(),"RACE DRIVER GRID     /     2008",21,14,520,21,9,Gold,true);
  Caption(new Label(),"Clean up older mods",19,34,735,42,21,Color.White,true);
  Caption(new Label(),"Choose the game folder. Only checked items move to the archive beside it.",22,80,744,25,10,Soft,false);
  folder.SetBounds(25,117,530,28);folder.AllowDrop=true;Controls.Add(folder);
  ButtonAt(browse,"Browse…",565,112,98,false,Pick);
  ButtonAt(scan,"Scan",673,112,92,false,Scan);
  Caption(summary,"Select Grid.exe to start.",22,161,738,27,10,Gold,true);
  list.SetBounds(25,192,740,243);list.View=View.Details;list.CheckBoxes=true;list.FullRowSelect=true;list.HideSelection=false;
  list.BackColor=Color.FromArgb(27,35,47);list.ForeColor=Color.White;list.BorderStyle=BorderStyle.None;
  list.HeaderStyle=ColumnHeaderStyle.Nonclickable;list.ShowItemToolTips=true;
  list.Columns.Add("File or folder in GRID",445);list.Columns.Add("Type",156);list.Columns.Add("Size",107,HorizontalAlignment.Right);
  Controls.Add(list);
  Caption(details,"Your current renderer, game files and saves stay in place.",22,446,740,62,9.5f,Soft,false);
  ButtonAt(undo,"Undo last cleanup",25,520,181,false,Undo);
  ButtonAt(kept,"Skipped items",216,520,151,false,Skipped);
  ButtonAt(clean,"Archive selected",538,520,227,true,Archive);
  clean.Enabled=kept.Enabled=false;
  folder.TextChanged+=delegate{ClearList();summary.Text="Scan this folder to preview older versions.";details.Text="Your current renderer, game files and saves stay in place.";};
  folder.DragEnter+=(s,e)=>{if(e.Data.GetDataPresent(DataFormats.FileDrop))e.Effect=DragDropEffects.Copy;};
  folder.DragDrop+=(s,e)=>{var paths=e.Data.GetData(DataFormats.FileDrop)as string[];if(paths!=null&&paths.Length==1){folder.Text=paths[0];Scan();}};
  list.ItemChecked+=delegate{if(preview!=null&&!busy)UpdateCount();};
  folder.Text=Find(args);
  Shown+=delegate{if(folder.Text.Length>0)Scan();};
  FormClosing+=(s,e)=>{if(busy)e.Cancel=true;};
 }
 void ClearList(){preview=null;list.Items.Clear();clean.Enabled=kept.Enabled=false;}
 void Pick(){
  using(var d=new OpenFileDialog{Title="Select Grid.exe",Filter="Race Driver GRID|Grid.exe",CheckFileExists=true}){
   if(Directory.Exists(folder.Text))d.InitialDirectory=folder.Text;
   if(d.ShowDialog(this)==DialogResult.OK){folder.Text=Path.GetDirectoryName(d.FileName);Scan();}
  }
 }
 void Skipped(){
  if(preview!=null)MessageBox.Show(this,String.Join("\r\n",preview.Skipped.Take(16)),"Kept in place");
 }
 void UpdateCount(){
  if(preview==null)return;
  var selection=list.CheckedItems.Cast<ListViewItem>().Select(i=>(Cleaner.Item)i.Tag).ToArray();
  string status=list.Items.Count==0?"No matching leftovers":selection.Length+" of "+list.Items.Count+" selected    /    "+SizeOf(selection.Sum(i=>i.Bytes));
  summary.Text="GRID "+preview.Release+" active    /    "+status+(preview.Skipped.Count>0?"    /    "+preview.Skipped.Count+" skipped":"");
  clean.Enabled=!busy&&selection.Length>0;kept.Enabled=!busy&&preview.Skipped.Count>0;
 }
 void Work(string action,Func<object> job,Action<object> finish){
  if(busy)return;
  busy=true;folder.Enabled=clean.Enabled=browse.Enabled=scan.Enabled=list.Enabled=kept.Enabled=undo.Enabled=false;
  UseWaitCursor=true;summary.Text=action;details.Text="";
  var work=new BackgroundWorker();
  work.DoWork+=(s,e)=>e.Result=job();
  work.RunWorkerCompleted+=(s,e)=>{
   busy=false;UseWaitCursor=false;folder.Enabled=browse.Enabled=scan.Enabled=list.Enabled=undo.Enabled=true;
   work.Dispose();
   if(e.Error!=null){
    ClearList();summary.Text="Stopped";details.Text=e.Error.Message;
    MessageBox.Show(this,e.Error.Message,"GRID cleanup",MessageBoxButtons.OK,MessageBoxIcon.Warning);
   }else finish(e.Result);
  };
  work.RunWorkerAsync();
 }
 void Scan(){
  string target=folder.Text;ClearList();
  Work("Scanning known mod files…",()=>Cleaner.Scan(target),obj=>{
   var p=(Cleaner.Plan)obj;
   folder.Text=p.Root;list.BeginUpdate();
   foreach(var i in p.Items){
    var row=new ListViewItem(new[]{i.Rule.Name,i.Label,SizeOf(i.Bytes)});
    row.Checked=true;row.Tag=i;row.ToolTipText=i.Rule.Name+"   /   "+i.Files+" file(s)";list.Items.Add(row);
   }
   list.EndUpdate();preview=p;UpdateCount();
   details.Text=p.Items.Count==0?"The current renderer and its support files stay in place.":"Archive folder\r\n"+p.Store;
  });
 }
 void Archive(){
  if(preview==null||list.CheckedItems.Count==0)return;
  var names=list.CheckedItems.Cast<ListViewItem>().Select(i=>((Cleaner.Item)i.Tag).Rule.Name).ToArray();
  var p=preview;
  if(MessageBox.Show(this,"Move "+names.Length+" selected entries to\r\n"+p.Store+
    "\r\n\r\nUse Undo last cleanup before rolling back to an older graphics version.","Archive older versions",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
  Work("Moving and verifying selected files…",()=>Cleaner.Apply(p,names),obj=>{
   ClearList();summary.Text="Cleanup complete. GRID "+p.Release+" remains installed.";details.Text="Archived "+names.Length+" entries in\r\n"+obj;
  });
 }
 void Undo(){
  string target=folder.Text;
  if(MessageBox.Show(this,"Return the last archived batch to this game folder? Existing files will never be overwritten.","Undo last cleanup",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)!=DialogResult.Yes)return;
  Work("Verifying the archive and restoring files…",()=>Cleaner.Undo(target),obj=>{ClearList();summary.Text="Cleanup undone";details.Text=(string)obj;});
 }
 [STAThread] static void Main(string[] args){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  bool owner;
  using(var gate=new Mutex(true,@"Local\GRIDCleanup22Window",out owner)){
   if(!owner){MessageBox.Show("GRID cleanup is already open.");return;}
   Application.Run(new CleanupWindow(args));
  }
 }
}
