import { defineConfig } from 'vitepress'

const repo = 'https://github.com/LinLVEO/FLINT_CHAN'
const acsRepo = 'https://github.com/LinLVEO/ACS'
const acsRepoZh = 'https://github.com/LinLVEO/ACS/blob/main/README.zh-CN.md'

const en = {
  nav: [
    { text: 'Overview', link: '/overview' },
    { text: 'Architecture', link: '/architecture' },
    { text: 'TIOW', link: '/tiow' },
    { text: 'Tools', link: '/tools' },
    { text: 'Showcase', link: '/showcase' },
    { text: 'ACS', link: acsRepo },
    { text: '中文', link: '/zh-CN/' },
  ],
  sidebar: [
    {
      text: 'FLINT_CHAN',
      items: [
        { text: 'Overview', link: '/overview' },
        { text: 'Compiler and verification', link: '/architecture' },
        { text: 'TIOW', link: '/tiow' },
        { text: 'Tools', link: '/tools' },
        { text: 'Showcase', link: '/showcase' },
        { text: 'ACS — AIagent Code Workbench', link: acsRepo },
      ],
    },
  ],
  outline: { level: [2, 3], label: 'On this page' },
  docFooter: { prev: 'Previous', next: 'Next' },
  footer: {
    message: 'FLINT_CHAN — agent-native toolchain',
    copyright: 'MIT / CC BY 4.0',
  },
}

const zh = {
  nav: [
    { text: '总览', link: '/zh-CN/overview' },
    { text: '架构', link: '/zh-CN/architecture' },
    { text: '思考代替文字', link: '/zh-CN/tiow' },
    { text: '工具', link: '/zh-CN/tools' },
    { text: '语言看板', link: '/zh-CN/showcase' },
    { text: 'ACS', link: acsRepoZh },
    { text: 'English', link: '/' },
  ],
  sidebar: [
    {
      text: 'FLINT_CHAN',
      items: [
        { text: '总览', link: '/zh-CN/overview' },
        { text: '编译器与验证', link: '/zh-CN/architecture' },
        { text: '思考代替文字', link: '/zh-CN/tiow' },
        { text: '工具', link: '/zh-CN/tools' },
        { text: '语言看板', link: '/zh-CN/showcase' },
        { text: 'ACS —— AIagent 代码工作台', link: acsRepoZh },
      ],
    },
  ],
  outline: { level: [2, 3], label: '本页目录' },
  docFooter: { prev: '上一页', next: '下一页' },
  footer: {
    message: 'FLINT_CHAN —— 面向 agent 全链路开发',
    copyright: 'MIT / CC BY 4.0',
  },
  search: {
    provider: 'local',
    options: {
      translations: {
        button: { buttonText: '搜索文档', buttonAriaLabel: '搜索文档' },
        modal: {
          noResultsText: '没有找到结果',
          resetButtonTitle: '清除查询条件',
          footer: { selectText: '选择', navigateText: '切换', closeText: '关闭' },
        },
      },
    },
  },
}

export default defineConfig({
  base: '/FLINT_CHAN/',
  cleanUrls: true,
  locales: {
    root: {
      label: 'English',
      lang: 'en-US',
      title: 'FLINT_CHAN — agent-native toolchain',
      description: 'A self-contained Windows x64 language and toolchain for agent-driven development, with a native FLC validation chain built around TIOW.',
      themeConfig: { ...en, socialLinks: [{ icon: 'github', link: repo }] },
    },
    'zh-CN': {
      label: '简体中文',
      lang: 'zh-CN',
      title: 'FLINT_CHAN —— 面向 agent 全链路开发',
      description: '面向 agent 全链路开发的 Windows x64 自包含语言与工具链，以 TIOW 方法组织原生 FLC 校验链。',
      themeConfig: { ...zh, socialLinks: [{ icon: 'github', link: repo }] },
    },
  },
})
