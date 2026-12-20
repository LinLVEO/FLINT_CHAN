import { defineConfig } from 'vitepress'

const repo = 'https://github.com/LinLVEO/FLINT_CHAN'

const en = {
  nav: [
    { text: 'Overview', link: '/overview' },
    { text: 'Architecture', link: '/architecture' },
    { text: 'Mistsea', link: '/mistsea' },
    { text: 'Tools', link: '/tools' },
    { text: '中文', link: '/zh-CN/' },
  ],
  sidebar: [
    {
      text: 'FLINT_CHAN',
      items: [
        { text: 'Overview', link: '/overview' },
        { text: 'Compiler and verification', link: '/architecture' },
        { text: 'Mistsea assertions', link: '/mistsea' },
        { text: 'Tools', link: '/tools' },
      ],
    },
  ],
  outline: { level: [2, 3], label: 'On this page' },
  docFooter: { prev: 'Previous', next: 'Next' },
  footer: {
    message: 'FLINT_CHAN — exploring new possibilities in the AI era',
    copyright: 'MIT / CC BY 4.0',
  },
}

const zh = {
  nav: [
    { text: '总览', link: '/zh-CN/overview' },
    { text: '架构', link: '/zh-CN/architecture' },
    { text: '迷雾海', link: '/zh-CN/mistsea' },
    { text: '工具', link: '/zh-CN/tools' },
    { text: 'English', link: '/' },
  ],
  sidebar: [
    {
      text: 'FLINT_CHAN',
      items: [
        { text: '总览', link: '/zh-CN/overview' },
        { text: '编译器与验证', link: '/zh-CN/architecture' },
        { text: '迷雾海断言', link: '/zh-CN/mistsea' },
        { text: '工具', link: '/zh-CN/tools' },
      ],
    },
  ],
  outline: { level: [2, 3], label: '本页目录' },
  docFooter: { prev: '上一页', next: '下一页' },
  footer: {
    message: 'FLINT_CHAN —— 探索 AI 时代新可能',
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
      title: 'FLINT_CHAN — Exploring New Possibilities in the AI Era',
      description: 'A self-contained Windows x64 language, compiler, standard library and executable-assertion system exploring new possibilities in the AI era.',
      themeConfig: { ...en, socialLinks: [{ icon: 'github', link: repo }] },
    },
    'zh-CN': {
      label: '简体中文',
      lang: 'zh-CN',
      title: 'FLINT_CHAN —— 探索 AI 时代新可能',
      description: '一个自包含的 Windows x64 语言、编译器、标准库与可执行断言系统，探索 AI 时代新可能。',
      themeConfig: { ...zh, socialLinks: [{ icon: 'github', link: repo }] },
    },
  },
})
