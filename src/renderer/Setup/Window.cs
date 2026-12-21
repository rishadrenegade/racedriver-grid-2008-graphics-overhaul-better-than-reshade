using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Reflection;
using System.Threading;

[assembly:AssemblyTitle("GRID Final 22")]
[assembly:AssemblyDescription("Race Driver GRID 2008 graphics preset installer")]
[assembly:AssemblyVersion("22.0.0.0")]

sealed class SetupWindow : Form {
 static readonly Color Ink=Color.FromArgb(18,23,31), Gold=Color.FromArgb(255,205,61), Dim=Color.FromArgb(191,201,215);
 readonly TextBox folder=new TextBox(), report=new TextBox();
 readonly Button install=new Button(), restore=new Button(), verify=new Button(), browse=new Button();
 readonly Label status=new Label();
 void LabelAt(string text,int x,int y,int w,int h,float points,Color color,bool bold){
  var l=new Label{Text=text,ForeColor=color,Font=new Font("Segoe UI",points,bold?FontStyle.Bold:FontStyle.Regular)};
  l.SetBounds(x,y,w,h);Controls.Add(l);
 }
 void ActionButton(Button b,string title,int x,int y,int w,bool focus){
  b.Text=title;b.SetBounds(x,y,w,38);b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderSize=0;
  b.BackColor=focus?Gold:Color.FromArgb(48,59,76);b.ForeColor=focus?Ink:Color.White;
  b.Font=new Font("Segoe UI",10,FontStyle.Bold);b.Cursor=Cursors.Hand;Controls.Add(b);
 }
 static string Locate(string[] args){
  if(args.Length>0)return args[0];
  var here=AppDomain.CurrentDomain.BaseDirectory;
  string[] paths={here,Path.Combine(here,".."),Environment.CurrentDirectory,
   @"D:\Grid Graphics overhaul pack\Race Driver - GRID",
   Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86),@"Steam\steamapps\common\Grid"),
   @"D:\SteamLibrary\steamapps\common\Grid"};
  foreach(var p in paths)if(File.Exists(Path.Combine(p,"Grid.exe")) && Directory.Exists(Path.Combine(p,"tracks")))return Final22.Normalize(p);
  return "";
 }
 public SetupWindow(string[] args){
  Text="Race Driver GRID   /   Final 22";ShowIcon=false;StartPosition=FormStartPosition.CenterScreen;
  AutoScaleDimensions=new SizeF(96F,96F);AutoScaleMode=AutoScaleMode.Dpi;
  FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
  Font=new Font("Segoe UI",10);BackColor=Ink;ForeColor=Color.White;
  ClientSize=new Size(618,460);
  LabelAt("RACE DRIVER GRID     /     2008",24,19,520,23,9,Gold,true);
  LabelAt("Final 22",22,40,560,47,24,Color.White,true);
  LabelAt("Soft     /     1920 × 1080     /     8× MSAA     /     Gamma  0.9",25,91,570,29,11,Dim,false);
  LabelAt("GAME FOLDER",25,139,530,22,9,Dim,true);
  folder.SetBounds(28,168,456,28);folder.Text=Locate(args);folder.AllowDrop=true;Controls.Add(folder);
  ActionButton(browse,"Browse…",494,161,96,false);
  ActionButton(install,"Back up && install",28,218,230,true);
  ActionButton(verify,"Verify",268,218,152,false);
  ActionButton(restore,"Restore",430,218,160,false);
  status.SetBounds(25,279,564,25);status.ForeColor=Gold;status.Font=new Font("Segoe UI",10,FontStyle.Bold);
  status.Text=folder.Text.Length>0?"Check the game folder before installing.":"Choose the folder containing Grid.exe.";Controls.Add(status);
  report.Multiline=true;report.ReadOnly=true;report.TabStop=false;report.ScrollBars=ScrollBars.Vertical;
  report.BorderStyle=BorderStyle.None;report.BackColor=Ink;report.ForeColor=Dim;
  report.SetBounds(28,310,568,132);
  report.Text="Close GRID and its launcher. The installer backs up each file it changes.\r\n\r\nYour track files, car models and career saves stay in place.\r\nThe lighting preset runs automatically with no in-game editor.";
  Controls.Add(report);
  browse.Click+=delegate{
   using(var dlg=new OpenFileDialog{Title="Select Grid.exe",Filter="Race Driver GRID|Grid.exe",CheckFileExists=true}){
    if(Directory.Exists(folder.Text))dlg.InitialDirectory=folder.Text;
    if(dlg.ShowDialog(this)==DialogResult.OK)folder.Text=Path.GetDirectoryName(dlg.FileName);
   }
  };
  folder.DragEnter+=(s,e)=>{if(e.Data.GetDataPresent(DataFormats.FileDrop))e.Effect=DragDropEffects.Copy;};
  folder.DragDrop+=(s,e)=>{var files=e.Data.GetData(DataFormats.FileDrop)as string[];if(files!=null&&files.Length==1)folder.Text=files[0];};
  install.Click+=delegate{Execute("apply");};verify.Click+=delegate{Execute("verify");};
  restore.Click+=delegate{
   if(MessageBox.Show(this,"Undo the last Final 22 install in this folder? Later edits will be kept.","Restore previous files",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes)Execute("restore");
  };
 }
 void Execute(string action){
  try{
   UseWaitCursor=true;
   folder.Text=Final22.Normalize(folder.Text);
   string docs=Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
   string result=Final22.Run(action,folder.Text,docs);
   report.Text=result;
   status.Text=action=="apply"?"Ready. Launch GRID normally.":action=="verify"?"File check":"Restore report";
  }catch(Exception e){status.Text="Setup stopped";report.Text=e.Message;}
  finally{UseWaitCursor=false;}
 }
 [STAThread] static void Main(string[] args){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  bool owner;
  using(var gate=new Mutex(true,@"Local\RaceDriverGridFinal22Setup",out owner)){
   if(!owner){MessageBox.Show("GRID Final 22 setup is already open.");return;}
   Application.Run(new SetupWindow(args));
  }
 }
}
